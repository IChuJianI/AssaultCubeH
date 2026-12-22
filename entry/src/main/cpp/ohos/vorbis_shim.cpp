// libvorbisfile-compatible shim over stb_vorbis.

#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.h"

#include "vorbis_shim.h"
#include <stdlib.h>
#include <string.h>

extern "C" {

int ov_open_callbacks(void *datasource, OggVorbis_File *vf, const char *initial, long ibytes, ov_callbacks callbacks) {
  (void)initial; (void)ibytes;
  memset(vf, 0, sizeof(*vf));
  vf->datasource = datasource;
  vf->cb = callbacks;
  vf->has_cb = 1;

  size_t cap = 65536, len = 0;
  unsigned char *buf = (unsigned char *)malloc(cap);
  if (!buf) return -1;
  if (initial && ibytes > 0) {
    if ((size_t)ibytes + 65536 > cap) { cap = (size_t)ibytes + 65536; buf = (unsigned char *)realloc(buf, cap); }
    memcpy(buf, initial, (size_t)ibytes);
    len = (size_t)ibytes;
  }
  for (;;) {
    if (len + 32768 > cap) {
      cap *= 2;
      unsigned char *nb = (unsigned char *)realloc(buf, cap);
      if (!nb) { free(buf); return -1; }
      buf = nb;
    }
    size_t got = callbacks.read_func(buf + len, 1, 32768, datasource);
    if (got == 0) break;
    len += got;
  }
  int err = 0;
  stb_vorbis *vb = stb_vorbis_open_memory(buf, (int)len, &err, NULL);
  if (!vb) {
    free(buf);
    return -1;
  }
  vf->vb = vb;
  vf->mem = buf;
  vf->memsize = (long)len;
  stb_vorbis_info si = stb_vorbis_get_info(vb);
  vf->info.version = 0;
  vf->info.channels = si.channels;
  vf->info.rate = (long)si.sample_rate;
  vf->info.bitrate_upper = -1;
  vf->info.bitrate_nominal = -1;
  vf->info.bitrate_lower = -1;
  vf->info.bitrate_window = -1;
  return 0;
}

long ov_read(OggVorbis_File *vf, char *buffer, int length, int bigendianp, int word, int sgned, int *bitstream) {
  (void)sgned;
  if (bitstream) *bitstream = 0;
  if (!vf || !vf->vb) return -1;
  if (word != 2) return -1;
  int ch = vf->info.channels;
  if (ch < 1 || ch > 8) return -1;
  int frames = length / (2 * ch);
  if (frames <= 0) return 0;
  int got = stb_vorbis_get_samples_short_interleaved((stb_vorbis *)vf->vb, ch, (short *)buffer, frames * ch);
  if (got <= 0) return 0;
  long bytes = (long)got * ch * 2;
  if (bigendianp) {
    short *p = (short *)buffer;
    for (long i = 0; i < bytes / 2; i++) p[i] = (short)(((unsigned short)p[i] >> 8) | ((unsigned short)p[i] << 8));
  }
  return bytes;
}

vorbis_info *ov_info(OggVorbis_File *vf, int link) {
  (void)link;
  return vf ? &vf->info : NULL;
}

double ov_time_total(OggVorbis_File *vf, int i) {
  (void)i;
  if (!vf || !vf->vb) return 0.0;
  return (double)stb_vorbis_stream_length_in_seconds((stb_vorbis *)vf->vb);
}

int ov_pcm_seek(OggVorbis_File *vf, ogg_int64_t pos) {
  if (!vf || !vf->vb) return -1;
  if (pos < 0) pos = 0;
  return stb_vorbis_seek((stb_vorbis *)vf->vb, (unsigned int)pos) ? 0 : -1;
}

int ov_time_seek_page(OggVorbis_File *vf, double pos) {
  if (!vf || !vf->vb) return -1;
  if (pos < 0.0) pos = 0.0;
  unsigned int frame = (unsigned int)(pos * (double)vf->info.rate);
  if (frame > 0xfffffff0u) frame = 0xfffffff0u;
  return stb_vorbis_seek_frame((stb_vorbis *)vf->vb, frame) ? 0 : -1;
}

int ov_clear(OggVorbis_File *vf) {
  if (!vf) return 0;
  if (vf->vb) {
    stb_vorbis_close((stb_vorbis *)vf->vb);
    vf->vb = NULL;
  }
  if (vf->mem) {
    free(vf->mem);
    vf->mem = NULL;
  }
  if (vf->has_cb && vf->cb.close_func) {
    vf->cb.close_func(vf->datasource);
  }
  vf->has_cb = 0;
  return 0;
}

} // extern "C"
