// OpenAL 1.1 subset implemented as a software mixer feeding an SDL3 audio stream.

#include "al1.h"
#include <SDL3/SDL.h>
#include <mutex>
#include <deque>
#include <unordered_map>
#include <vector>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <float.h>
#include <algorithm>

#define OUT_RATE 44100

struct ALCdevice { int unused; };
struct ALCcontext { int unused; };

struct ABuffer {
  bool alive = false;
  ALenum format = 0;
  int channels = 1;
  int bits = 16;
  int freq = 44100;
  std::vector<unsigned char> data;
  double duration = 0.0; // seconds
  double frames = 0.0;
};

struct ASource {
  bool alive = false;
  ALuint staticBuf = 0;
  std::deque<ALuint> queue;
  size_t processed = 0;
  ALenum state = AL_INITIAL;
  float gain = 1.0f;
  float pitch = 1.0f;
  float refDist = 1.0f;
  float rolloff = 1.0f;
  float maxDist = FLT_MAX;
  float pos[3] = {0, 0, 0};
  float vel[3] = {0, 0, 0};
  bool relative = false;
  bool looping = false;
  double offset = 0.0; // seconds into current playing buffer
};

struct AListener {
  float pos[3] = {0, 0, 0};
  float at[3] = {0, 0, -1};
  float up[3] = {0, 1, 0};
  float gain = 1.0f;
};

static std::mutex g_mtx;
static std::unordered_map<ALuint, ABuffer> g_buffers;
static std::unordered_map<ALuint, ASource> g_sources;
static AListener g_listener;
static ALuint g_nextBuf = 1, g_nextSrc = 1;
static ALenum g_err = AL_NO_ERROR;

static ALCdevice g_device;
static ALCcontext g_context;
static bool g_ctx_current = false;
static bool g_audio_started = false;
static SDL_AudioStream *g_stream = NULL;

static void set_err(ALenum e) {
  if (g_err == AL_NO_ERROR) g_err = e;
}

/* ------------------------------------------------------------------ */
/* audio callback                                                      */
/* ------------------------------------------------------------------ */

struct PanGain {
  float gain; // total attenuation (incl. source gain & listener gain)
  float pl, pr;
};

static void compute_pan(const ASource &s, const float *lpos, const float *right, float lgain,
                        float *outGain, float *outL, float *outR) {
  float dx, dy, dz;
  if (s.relative) {
    dx = s.pos[0]; dy = s.pos[1]; dz = s.pos[2];
  } else {
    dx = s.pos[0] - lpos[0];
    dy = s.pos[1] - lpos[1];
    dz = s.pos[2] - lpos[2];
  }
  float dist = sqrtf(dx * dx + dy * dy + dz * dz);
  float d = dist > s.refDist ? dist : s.refDist;
  if (d > s.maxDist) d = s.maxDist;
  float a = s.refDist / (s.refDist + s.rolloff * (d - s.refDist));
  if (a > 1.0f) a = 1.0f;
  if (a < 0.0f) a = 0.0f;
  if (s.relative && s.pos[0] == 0.0f && s.pos[1] == 0.0f && s.pos[2] == 0.0f) a = 1.0f;
  float pan = dist > 1e-4f ? (dx * right[0] + dy * right[1] + dz * right[2]) / dist : 0.0f;
  if (pan > 1.0f) pan = 1.0f;
  if (pan < -1.0f) pan = -1.0f;
  float ang = (pan + 1.0f) * 0.25f * (float)M_PI;
  float pl = cosf(ang) * 1.41421356f;
  float pr = sinf(ang) * 1.41421356f;
  if (pl > 1.0f) pl = 1.0f;
  if (pr > 1.0f) pr = 1.0f;
  *outGain = s.gain * a * lgain;
  *outL = pl;
  *outR = pr;
}

static inline float sample_at(const ABuffer &b, size_t frame, int c) {
  if (b.bits == 8) {
    const signed char *p = (const signed char *)&b.data[0];
    return p[frame * (size_t)b.channels + (size_t)c] / 128.0f;
  } else {
    const short *p = (const short *)&b.data[0];
    return p[frame * (size_t)b.channels + (size_t)c] / 32768.0f;
  }
}

static void mix_source(ASource &s, float *outL, float *outR, int n,
                       const float *lpos, const float *right, float lgain) {
  if (!s.alive || s.state != AL_PLAYING) return;
  ALuint bid = 0;
  if (s.staticBuf) {
    bid = s.staticBuf;
  } else if (s.processed < s.queue.size()) {
    bid = s.queue[s.processed];
  } else {
    s.state = AL_STOPPED;
    s.offset = 0.0;
    return;
  }
  std::unordered_map<ALuint, ABuffer>::iterator bit = g_buffers.find(bid);
  if (bit == g_buffers.end() || !bit->second.alive || bit->second.data.empty() ||
      bit->second.duration <= 0.0) {
    s.state = AL_STOPPED;
    s.offset = 0.0;
    return;
  }
  ABuffer *b = &bit->second;
  float gBase, pl, pr;
  compute_pan(s, lpos, right, lgain, &gBase, &pl, &pr);
  float gl = gBase * pl, gr = gBase * pr;
  int ch = b->channels;
  double totalFrames = b->frames;
  double pos = s.offset * (double)b->freq;
  double step = (double)s.pitch * (double)b->freq / (double)OUT_RATE;
  if (step <= 0.0) step = 0.001;
  int i = 0;
  bool stopped = false;
  while (i < n) {
    if (pos >= totalFrames) {
      if (s.staticBuf) {
        if (s.looping) {
          pos = fmod(pos, totalFrames);
        } else {
          s.state = AL_STOPPED;
          s.offset = 0.0;
          stopped = true;
          break;
        }
      } else {
        s.processed++;
        pos -= totalFrames;
        if (pos < 0.0) pos = 0.0;
        if (s.processed >= s.queue.size()) {
          s.state = AL_STOPPED;
          s.offset = 0.0;
          stopped = true;
          break;
        }
        // find next valid buffer
        bool found = false;
        while (s.processed < s.queue.size()) {
          std::unordered_map<ALuint, ABuffer>::iterator nit = g_buffers.find(s.queue[s.processed]);
          if (nit != g_buffers.end() && nit->second.alive && !nit->second.data.empty() &&
              nit->second.duration > 0.0) {
            b = &nit->second;
            ch = b->channels;
            totalFrames = b->frames;
            step = (double)s.pitch * (double)b->freq / (double)OUT_RATE;
            if (step <= 0.0) step = 0.001;
            found = true;
            break;
          }
          s.processed++;
        }
        if (!found) {
          s.state = AL_STOPPED;
          s.offset = 0.0;
          stopped = true;
          break;
        }
        continue;
      }
    }
    size_t f0 = (size_t)pos;
    float frac = (float)(pos - (double)f0);
    size_t f1 = (f0 + 1 < (size_t)totalFrames) ? f0 + 1 : f0;
    float sl, sr;
    if (ch == 1) {
      float a = sample_at(*b, f0, 0), c = sample_at(*b, f1, 0);
      sl = sr = a + (c - a) * frac;
    } else {
      float l0 = sample_at(*b, f0, 0), r0 = sample_at(*b, f0, 1);
      float l1 = sample_at(*b, f1, 0), r1 = sample_at(*b, f1, 1);
      sl = l0 + (l1 - l0) * frac;
      sr = r0 + (r1 - r0) * frac;
    }
    outL[i] += sl * gl;
    outR[i] += sr * gr;
    pos += step;
    i++;
  }
  if (!stopped) {
    s.offset = pos / (double)b->freq;
  }
}

static void mix_chunk(float *outL, float *outR, int n) {
  std::lock_guard<std::mutex> lock(g_mtx);
  memset(outL, 0, sizeof(float) * (size_t)n);
  memset(outR, 0, sizeof(float) * (size_t)n);
  // listener right vector = normalize(cross(at, up))
  float rx = g_listener.at[1] * g_listener.up[2] - g_listener.at[2] * g_listener.up[1];
  float ry = g_listener.at[2] * g_listener.up[0] - g_listener.at[0] * g_listener.up[2];
  float rz = g_listener.at[0] * g_listener.up[1] - g_listener.at[1] * g_listener.up[0];
  float rl = sqrtf(rx * rx + ry * ry + rz * rz);
  if (rl > 1e-6f) { rx /= rl; ry /= rl; rz /= rl; }
  else { rx = 1.0f; ry = 0.0f; rz = 0.0f; }
  float right[3] = {rx, ry, rz};
  for (std::unordered_map<ALuint, ASource>::iterator it = g_sources.begin(); it != g_sources.end(); ++it) {
    mix_source(it->second, outL, outR, n, g_listener.pos, right, g_listener.gain);
  }
}

static void SDLCALL audio_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount) {
  (void)userdata; (void)total_amount;
  if (additional_amount <= 0) return;
  int frames = additional_amount / 4; // S16 stereo
  if (frames <= 0) return;
  static std::vector<float> l, rr;
  static std::vector<short> out;
  const int CHUNK = 1024;
  l.resize(CHUNK); rr.resize(CHUNK); out.resize(CHUNK * 2);
  while (frames > 0) {
    int n = frames > CHUNK ? CHUNK : frames;
    mix_chunk(&l[0], &rr[0], n);
    for (int i = 0; i < n; i++) {
      float a = l[i], b = rr[i];
      if (a > 1.0f) a = 1.0f; else if (a < -1.0f) a = -1.0f;
      if (b > 1.0f) b = 1.0f; else if (b < -1.0f) b = -1.0f;
      out[i * 2] = (short)(a * 32767.0f);
      out[i * 2 + 1] = (short)(b * 32767.0f);
    }
    SDL_PutAudioStreamData(stream, &out[0], n * 4);
    frames -= n;
  }
}

static void audio_start() {
  if (g_audio_started) return;
  g_audio_started = true;
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    fprintf(stderr, "[al_emu] SDL audio init failed: %s\n", SDL_GetError());
    return;
  }
  SDL_AudioSpec spec;
  spec.format = SDL_AUDIO_S16LE;
  spec.channels = 2;
  spec.freq = OUT_RATE;
  g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio_callback, NULL);
  if (!g_stream) {
    fprintf(stderr, "[al_emu] SDL_OpenAudioDeviceStream failed: %s\n", SDL_GetError());
    return;
  }
  SDL_ResumeAudioStreamDevice(g_stream);
  fprintf(stderr, "[al_emu] audio started at %d Hz\n", OUT_RATE);
}

/* ------------------------------------------------------------------ */
/* buffers                                                             */
/* ------------------------------------------------------------------ */

static void parse_format(ALenum format, int *ch, int *bits) {
  switch (format) {
    case AL_FORMAT_MONO8: *ch = 1; *bits = 8; break;
    case AL_FORMAT_MONO16: *ch = 1; *bits = 16; break;
    case AL_FORMAT_STEREO8: *ch = 2; *bits = 8; break;
    case AL_FORMAT_STEREO16: *ch = 2; *bits = 16; break;
    default: *ch = 0; *bits = 0; break;
  }
}

void alGenBuffers(ALsizei n, ALuint *buffers) {
  std::lock_guard<std::mutex> lock(g_mtx);
  for (ALsizei i = 0; i < n; i++) {
    ALuint id = g_nextBuf++;
    ABuffer b;
    b.alive = true;
    g_buffers[id] = b;
    buffers[i] = id;
  }
}

void alDeleteBuffers(ALsizei n, const ALuint *buffers) {
  std::lock_guard<std::mutex> lock(g_mtx);
  for (ALsizei i = 0; i < n; i++) {
    std::unordered_map<ALuint, ABuffer>::iterator it = g_buffers.find(buffers[i]);
    if (it != g_buffers.end()) {
      if (it->second.alive) g_buffers.erase(it);
      else set_err(AL_INVALID_NAME);
    } else set_err(AL_INVALID_NAME);
  }
}

ALboolean alIsBuffer(ALuint buffer) {
  std::lock_guard<std::mutex> lock(g_mtx);
  std::unordered_map<ALuint, ABuffer>::iterator it = g_buffers.find(buffer);
  return (it != g_buffers.end() && it->second.alive) ? AL_TRUE : AL_FALSE;
}

void alBufferData(ALuint buffer, ALenum format, const void *data, ALsizei size, ALsizei freq) {
  std::lock_guard<std::mutex> lock(g_mtx);
  std::unordered_map<ALuint, ABuffer>::iterator it = g_buffers.find(buffer);
  if (it == g_buffers.end() || !it->second.alive) { set_err(AL_INVALID_NAME); return; }
  int ch, bits;
  parse_format(format, &ch, &bits);
  if (!ch) { set_err(AL_INVALID_ENUM); return; }
  if (size < 0 || freq <= 0) { set_err(AL_INVALID_VALUE); return; }
  ABuffer &b = it->second;
  b.format = format;
  b.channels = ch;
  b.bits = bits;
  b.freq = freq;
  b.data.assign((const unsigned char *)data, (const unsigned char *)data + (size_t)size);
  size_t frameBytes = (size_t)ch * (size_t)(bits / 8);
  b.frames = frameBytes ? (double)((size_t)size / frameBytes) : 0.0;
  b.duration = b.frames / (double)freq;
  // reset offsets of sources playing this buffer? leave untouched
}

/* ------------------------------------------------------------------ */
/* sources                                                             */
/* ------------------------------------------------------------------ */

void alGenSources(ALsizei n, ALuint *sources) {
  std::lock_guard<std::mutex> lock(g_mtx);
  for (ALsizei i = 0; i < n; i++) {
    ALuint id = g_nextSrc++;
    ASource s;
    s.alive = true;
    g_sources[id] = s;
    sources[i] = id;
  }
}

void alDeleteSources(ALsizei n, const ALuint *sources) {
  std::lock_guard<std::mutex> lock(g_mtx);
  for (ALsizei i = 0; i < n; i++) {
    std::unordered_map<ALuint, ASource>::iterator it = g_sources.find(sources[i]);
    if (it != g_sources.end()) g_sources.erase(it);
    else set_err(AL_INVALID_NAME);
  }
}

ALboolean alIsSource(ALuint source) {
  std::lock_guard<std::mutex> lock(g_mtx);
  std::unordered_map<ALuint, ASource>::iterator it = g_sources.find(source);
  return (it != g_sources.end() && it->second.alive) ? AL_TRUE : AL_FALSE;
}

static ASource *get_source_locked(ALuint id) {
  std::unordered_map<ALuint, ASource>::iterator it = g_sources.find(id);
  if (it == g_sources.end() || !it->second.alive) { set_err(AL_INVALID_NAME); return NULL; }
  return &it->second;
}

void alSourcei(ALuint source, ALenum param, ALint value) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  switch (param) {
    case AL_BUFFER: {
      ALuint b = (ALuint)value;
      if (b == 0) {
        s->staticBuf = 0;
        s->offset = 0.0;
        s->state = AL_INITIAL;
      } else {
        std::unordered_map<ALuint, ABuffer>::iterator it = g_buffers.find(b);
        if (it == g_buffers.end() || !it->second.alive) { set_err(AL_INVALID_VALUE); return; }
        if (!s->queue.empty()) { set_err(AL_INVALID_OPERATION); return; }
        s->staticBuf = b;
        s->offset = 0.0;
        s->state = AL_INITIAL;
      }
      break;
    }
    case AL_LOOPING: s->looping = value != 0; break;
    case AL_SOURCE_RELATIVE: s->relative = value != 0; break;
    default: set_err(AL_INVALID_ENUM); break;
  }
}

void alSourcef(ALuint source, ALenum param, ALfloat value) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  switch (param) {
    case AL_GAIN: if (value < 0.0f) { set_err(AL_INVALID_VALUE); return; } s->gain = value; break;
    case AL_PITCH: if (value <= 0.0f) { set_err(AL_INVALID_VALUE); return; } s->pitch = value; break;
    case AL_REFERENCE_DISTANCE: if (value < 0.0f) { set_err(AL_INVALID_VALUE); return; } s->refDist = value; break;
    case AL_ROLLOFF_FACTOR: if (value < 0.0f) { set_err(AL_INVALID_VALUE); return; } s->rolloff = value; break;
    case AL_MAX_DISTANCE: s->maxDist = value; break;
    case AL_SEC_OFFSET: {
      double maxDur = 0.0;
      if (s->staticBuf) {
        std::unordered_map<ALuint, ABuffer>::iterator it = g_buffers.find(s->staticBuf);
        if (it != g_buffers.end()) maxDur = it->second.duration;
      }
      double v = value;
      if (v < 0.0) v = 0.0;
      if (maxDur > 0.0 && v > maxDur) v = maxDur;
      s->offset = v;
      break;
    }
    case AL_MIN_GAIN: case AL_MAX_GAIN: case AL_CONE_INNER_ANGLE: case AL_CONE_OUTER_ANGLE:
    case AL_CONE_OUTER_GAIN:
      break;
    default: set_err(AL_INVALID_ENUM); break;
  }
}

void alSource3f(ALuint source, ALenum param, ALfloat v1, ALfloat v2, ALfloat v3) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  switch (param) {
    case AL_POSITION: s->pos[0] = v1; s->pos[1] = v2; s->pos[2] = v3; break;
    case AL_VELOCITY: s->vel[0] = v1; s->vel[1] = v2; s->vel[2] = v3; break;
    case AL_DIRECTION: break;
    default: set_err(AL_INVALID_ENUM); break;
  }
}

void alSourcefv(ALuint source, ALenum param, const ALfloat *values) {
  if (param == AL_POSITION || param == AL_VELOCITY || param == AL_DIRECTION) {
    alSource3f(source, param, values[0], values[1], values[2]);
  }
}

void alGetSourcei(ALuint source, ALenum param, ALint *value) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) { if (value) *value = 0; return; }
  switch (param) {
    case AL_SOURCE_STATE: *value = (ALint)s->state; break;
    case AL_BUFFERS_QUEUED: *value = (ALint)s->queue.size(); break;
    case AL_BUFFERS_PROCESSED: *value = (ALint)s->processed; break;
    case AL_SOURCE_TYPE:
      if (s->staticBuf) *value = AL_STATIC;
      else if (!s->queue.empty()) *value = AL_STREAMING;
      else *value = AL_UNDETERMINED;
      break;
    case AL_BUFFER: *value = (ALint)s->staticBuf; break;
    default: set_err(AL_INVALID_ENUM); *value = 0; break;
  }
}

void alGetSourcef(ALuint source, ALenum param, ALfloat *value) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) { if (value) *value = 0; return; }
  switch (param) {
    case AL_GAIN: *value = s->gain; break;
    case AL_PITCH: *value = s->pitch; break;
    case AL_REFERENCE_DISTANCE: *value = s->refDist; break;
    case AL_ROLLOFF_FACTOR: *value = s->rolloff; break;
    case AL_MAX_DISTANCE: *value = s->maxDist; break;
    case AL_SEC_OFFSET: *value = (ALfloat)s->offset; break;
    case AL_SAMPLE_OFFSET: {
      double f = 44100.0;
      if (s->staticBuf) {
        std::unordered_map<ALuint, ABuffer>::iterator it = g_buffers.find(s->staticBuf);
        if (it != g_buffers.end()) f = (double)it->second.freq;
      }
      *value = (ALfloat)(s->offset * f);
      break;
    }
    default: set_err(AL_INVALID_ENUM); *value = 0; break;
  }
}

void alGetSourcefv(ALuint source, ALenum param, ALfloat *values) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  switch (param) {
    case AL_POSITION: values[0] = s->pos[0]; values[1] = s->pos[1]; values[2] = s->pos[2]; break;
    case AL_VELOCITY: values[0] = s->vel[0]; values[1] = s->vel[1]; values[2] = s->vel[2]; break;
    default: set_err(AL_INVALID_ENUM); break;
  }
}

void alSourcePlay(ALuint source) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  if (s->state == AL_PLAYING) return;
  if (s->state == AL_PAUSED) { s->state = AL_PLAYING; return; }
  // INITIAL or STOPPED -> play from start
  s->offset = 0.0;
  s->processed = 0;
  s->state = AL_PLAYING;
}

void alSourcePause(ALuint source) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  if (s->state == AL_PLAYING) s->state = AL_PAUSED;
}

void alSourceStop(ALuint source) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  s->state = AL_STOPPED;
  s->offset = 0.0;
  s->processed = 0;
}

void alSourceRewind(ALuint source) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  s->state = AL_INITIAL;
  s->offset = 0.0;
  s->processed = 0;
}

void alSourceQueueBuffers(ALuint source, ALsizei nb, const ALuint *buffers) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  if (s->staticBuf) { set_err(AL_INVALID_OPERATION); return; }
  for (ALsizei i = 0; i < nb; i++) {
    std::unordered_map<ALuint, ABuffer>::iterator it = g_buffers.find(buffers[i]);
    if (it == g_buffers.end() || !it->second.alive) { set_err(AL_INVALID_NAME); return; }
    s->queue.push_back(buffers[i]);
  }
}

void alSourceUnqueueBuffers(ALuint source, ALsizei nb, ALuint *buffers) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ASource *s = get_source_locked(source);
  if (!s) return;
  if (nb < 0 || (size_t)nb > s->processed) { set_err(AL_INVALID_VALUE); return; }
  for (ALsizei i = 0; i < nb; i++) {
    buffers[i] = s->queue.front();
    s->queue.pop_front();
    s->processed--;
  }
}

/* ------------------------------------------------------------------ */
/* listener / global                                                   */
/* ------------------------------------------------------------------ */

void alListenerf(ALenum param, ALfloat value) {
  std::lock_guard<std::mutex> lock(g_mtx);
  if (param == AL_GAIN) g_listener.gain = value;
  else set_err(AL_INVALID_ENUM);
}

void alListener3f(ALenum param, ALfloat v1, ALfloat v2, ALfloat v3) {
  std::lock_guard<std::mutex> lock(g_mtx);
  if (param == AL_POSITION) { g_listener.pos[0] = v1; g_listener.pos[1] = v2; g_listener.pos[2] = v3; }
  else if (param == AL_VELOCITY) {}
  else set_err(AL_INVALID_ENUM);
}

void alListenerfv(ALenum param, const ALfloat *values) {
  std::lock_guard<std::mutex> lock(g_mtx);
  if (param == AL_POSITION) {
    g_listener.pos[0] = values[0]; g_listener.pos[1] = values[1]; g_listener.pos[2] = values[2];
  } else if (param == AL_ORIENTATION) {
    g_listener.at[0] = values[0]; g_listener.at[1] = values[1]; g_listener.at[2] = values[2];
    g_listener.up[0] = values[3]; g_listener.up[1] = values[4]; g_listener.up[2] = values[5];
  } else if (param == AL_VELOCITY) {
  } else set_err(AL_INVALID_ENUM);
}

void alDistanceModel(ALenum model) {
  (void)model;
}

ALenum alGetError(void) {
  std::lock_guard<std::mutex> lock(g_mtx);
  ALenum e = g_err;
  g_err = AL_NO_ERROR;
  return e;
}

const ALchar *alGetString(ALenum param) {
  switch (param) {
    case AL_VENDOR: return "AC-OHOS";
    case AL_VERSION: return "1.1";
    case AL_RENDERER: return "SDL3 software mixer";
    case AL_EXTENSIONS: return "";
    default: return "";
  }
}

/* ------------------------------------------------------------------ */
/* ALC                                                                 */
/* ------------------------------------------------------------------ */

ALCdevice *alcOpenDevice(const ALCchar *devicename) {
  (void)devicename;
  return &g_device;
}

ALCboolean alcCloseDevice(ALCdevice *device) {
  (void)device;
  return ALC_TRUE;
}

ALCcontext *alcCreateContext(ALCdevice *device, const ALCint *attrlist) {
  (void)device; (void)attrlist;
  return &g_context;
}

ALCboolean alcMakeContextCurrent(ALCcontext *context) {
  g_ctx_current = context != NULL;
  if (context) audio_start();
  return ALC_TRUE;
}

void alcDestroyContext(ALCcontext *context) {
  (void)context;
}

ALCboolean alcIsExtensionPresent(ALCdevice *device, const ALCchar *extname) {
  (void)device; (void)extname;
  return AL_FALSE;
}

const ALCchar *alcGetString(ALCdevice *device, ALCenum param) {
  (void)device;
  switch (param) {
    case ALC_DEVICE_SPECIFIER: return "SDL3 Audio";
    case ALC_DEFAULT_DEVICE_SPECIFIER: return "SDL3 Audio";
    case ALC_EXTENSIONS: return "";
    default: return "";
  }
}

ALCenum alcGetError(ALCdevice *device) {
  (void)device;
  return ALC_NO_ERROR;
}

void alcSuspendContext(ALCcontext *context) { (void)context; }
void alcProcessContext(ALCcontext *context) { (void)context; }
