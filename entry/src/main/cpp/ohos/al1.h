// Minimal OpenAL 1.1 compatible API implemented over SDL3 audio (see al_emu.cpp).

#ifndef AC_OHOS_AL1_H
#define AC_OHOS_AL1_H

#ifdef __cplusplus
extern "C" {
#endif

typedef char           ALboolean;
typedef char           ALchar;
typedef signed char    ALbyte;
typedef unsigned char  ALubyte;
typedef short          ALshort;
typedef unsigned short ALushort;
typedef int            ALint;
typedef unsigned int   ALuint;
typedef int            ALsizei;
typedef int            ALenum;
typedef float          ALfloat;
typedef double         ALdouble;

typedef char           ALCboolean;
typedef char           ALCchar;
typedef signed char    ALCbyte;
typedef unsigned char  ALCubyte;
typedef short          ALCshort;
typedef unsigned short ALCushort;
typedef int            ALCint;
typedef unsigned int   ALCuint;
typedef int            ALCsizei;
typedef int            ALCenum;
typedef float          ALCfloat;
typedef double         ALCdouble;

typedef struct ALCdevice ALCdevice;
typedef struct ALCcontext ALCcontext;

#define AL_FALSE 0
#define AL_TRUE  1
#define AL_NONE  0

/* errors */
#define AL_NO_ERROR          0
#define AL_INVALID_NAME      0xA001
#define AL_INVALID_ENUM      0xA002
#define AL_INVALID_VALUE     0xA003
#define AL_INVALID_OPERATION 0xA004
#define AL_OUT_OF_MEMORY     0xA005

/* source states */
#define AL_INITIAL 0x1011
#define AL_PLAYING 0x1012
#define AL_PAUSED  0x1013
#define AL_STOPPED 0x1014

/* source properties */
#define AL_GAIN                 0x100A
#define AL_MIN_GAIN             0x100D
#define AL_MAX_GAIN             0x100E
#define AL_ORIENTATION          0x100F
#define AL_PITCH                0x1003
#define AL_POSITION             0x1004
#define AL_DIRECTION            0x1005
#define AL_VELOCITY             0x1006
#define AL_LOOPING              0x1007
#define AL_BUFFER               0x1009
#define AL_SOURCE_STATE         0x1010
#define AL_BUFFERS_QUEUED       0x1015
#define AL_BUFFERS_PROCESSED    0x1016
#define AL_REFERENCE_DISTANCE   0x1020
#define AL_ROLLOFF_FACTOR       0x1021
#define AL_CONE_OUTER_GAIN      0x1022
#define AL_MAX_DISTANCE         0x1023
#define AL_SEC_OFFSET           0x1024
#define AL_SAMPLE_OFFSET        0x1025
#define AL_BYTE_OFFSET          0x1026
#define AL_SOURCE_TYPE          0x1027
#define AL_SOURCE_RELATIVE      0x0202
#define AL_CONE_INNER_ANGLE     0x1001
#define AL_CONE_OUTER_ANGLE     0x1002

#define AL_STATIC      0x1028
#define AL_STREAMING   0x1029
#define AL_UNDETERMINED 0x1030

#define AL_DISTANCE_MODEL        0xD000
#define AL_NONE_DISTANCE_MODEL   0xD001
#define AL_INVERSE_DISTANCE      0xD002
#define AL_INVERSE_DISTANCE_CLAMPED 0xD003
#define AL_LINEAR_DISTANCE       0xD004
#define AL_LINEAR_DISTANCE_CLAMPED 0xD005
#define AL_EXPONENT_DISTANCE     0xD006
#define AL_EXPONENT_DISTANCE_CLAMPED 0xD007

/* formats */
#define AL_FORMAT_MONO8    0x1100
#define AL_FORMAT_MONO16   0x1101
#define AL_FORMAT_STEREO8  0x1102
#define AL_FORMAT_STEREO16 0x1103

/* strings */
#define AL_VENDOR     0xB001
#define AL_VERSION    0xB002
#define AL_RENDERER   0xB003
#define AL_EXTENSIONS 0xB004

/* ALC */
#define ALC_NO_ERROR            0
#define ALC_FALSE               0
#define ALC_TRUE                1
#define ALC_MAJOR_VERSION       0x1000
#define ALC_MINOR_VERSION       0x1001
#define ALC_ATTRIBUTES_SIZE     0x1002
#define ALC_ALL_ATTRIBUTES      0x1003
#define ALC_DEFAULT_DEVICE_SPECIFIER 0x1004
#define ALC_DEVICE_SPECIFIER    0x1005
#define ALC_EXTENSIONS          0x1006
#define ALC_FREQUENCY           0x1007
#define ALC_REFRESH             0x1008
#define ALC_SYNC                0x1009

/* buffer */
void alGenBuffers(ALsizei n, ALuint *buffers);
void alDeleteBuffers(ALsizei n, const ALuint *buffers);
ALboolean alIsBuffer(ALuint buffer);
void alBufferData(ALuint buffer, ALenum format, const void *data, ALsizei size, ALsizei freq);

/* sources */
void alGenSources(ALsizei n, ALuint *sources);
void alDeleteSources(ALsizei n, const ALuint *sources);
ALboolean alIsSource(ALuint source);
void alSourcei(ALuint source, ALenum param, ALint value);
void alSourcef(ALuint source, ALenum param, ALfloat value);
void alSource3f(ALuint source, ALenum param, ALfloat v1, ALfloat v2, ALfloat v3);
void alSourcefv(ALuint source, ALenum param, const ALfloat *values);
void alGetSourcei(ALuint source, ALenum param, ALint *value);
void alGetSourcef(ALuint source, ALenum param, ALfloat *value);
void alGetSourcefv(ALuint source, ALenum param, ALfloat *values);
void alSourcePlay(ALuint source);
void alSourcePause(ALuint source);
void alSourceStop(ALuint source);
void alSourceRewind(ALuint source);
void alSourceQueueBuffers(ALuint source, ALsizei nb, const ALuint *buffers);
void alSourceUnqueueBuffers(ALuint source, ALsizei nb, ALuint *buffers);

/* listener */
void alListenerf(ALenum param, ALfloat value);
void alListener3f(ALenum param, ALfloat v1, ALfloat v2, ALfloat v3);
void alListenerfv(ALenum param, const ALfloat *values);

/* global */
void alDistanceModel(ALenum model);
ALenum alGetError(void);
const ALchar *alGetString(ALenum param);

/* ALC */
ALCdevice *alcOpenDevice(const ALCchar *devicename);
ALCboolean alcCloseDevice(ALCdevice *device);
ALCcontext *alcCreateContext(ALCdevice *device, const ALCint *attrlist);
ALCboolean alcMakeContextCurrent(ALCcontext *context);
void alcDestroyContext(ALCcontext *context);
ALCboolean alcIsExtensionPresent(ALCdevice *device, const ALCchar *extname);
const ALCchar *alcGetString(ALCdevice *device, ALCenum param);
ALCenum alcGetError(ALCdevice *device);
void alcSuspendContext(ALCcontext *context);
void alcProcessContext(ALCcontext *context);

#ifdef __cplusplus
}
#endif

#endif /* AC_OHOS_AL1_H */
