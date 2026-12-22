// Minimal libvorbisfile-compatible API implemented over stb_vorbis (in memory).

#ifndef AC_OHOS_VORBIS_SHIM_H
#define AC_OHOS_VORBIS_SHIM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int64_t ogg_int64_t;

typedef struct vorbis_info {
  int version;
  int channels;
  long rate;
  long bitrate_upper;
  long bitrate_nominal;
  long bitrate_lower;
  long bitrate_window;
} vorbis_info;

typedef struct {
  size_t (*read_func)(void *ptr, size_t size, size_t nmemb, void *datasource);
  int (*seek_func)(void *datasource, ogg_int64_t offset, int whence);
  int (*close_func)(void *datasource);
  long (*tell_func)(void *datasource);
} ov_callbacks;

typedef struct OggVorbis_File {
  void *vb;
  unsigned char *mem;
  long memsize;
  void *datasource;
  ov_callbacks cb;
  int has_cb;
  vorbis_info info;
} OggVorbis_File;

int ov_open_callbacks(void *datasource, OggVorbis_File *vf, const char *initial, long ibytes, ov_callbacks callbacks);
long ov_read(OggVorbis_File *vf, char *buffer, int length, int bigendianp, int word, int sgned, int *bitstream);
vorbis_info *ov_info(OggVorbis_File *vf, int link);
double ov_time_total(OggVorbis_File *vf, int i);
int ov_pcm_seek(OggVorbis_File *vf, ogg_int64_t pos);
int ov_time_seek_page(OggVorbis_File *vf, double pos);
int ov_clear(OggVorbis_File *vf);

#ifdef __cplusplus
}
#endif

#endif /* AC_OHOS_VORBIS_SHIM_H */
