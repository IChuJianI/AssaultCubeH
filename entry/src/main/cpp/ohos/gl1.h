// OpenGL 1.x fixed-function compatibility API for AssaultCube on HarmonyOS.
// Implemented over OpenGL ES 3.0 in gl1.cpp (see there for details).

#ifndef AC_OHOS_GL1_H
#define AC_OHOS_GL1_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int   GLenum;
typedef unsigned char  GLboolean;
typedef unsigned int   GLbitfield;
typedef void           GLvoid;
typedef signed char    GLbyte;
typedef short          GLshort;
typedef int            GLint;
typedef int            GLsizei;
typedef unsigned char  GLubyte;
typedef unsigned short GLushort;
typedef unsigned int   GLuint;
typedef float          GLfloat;
typedef float          GLclampf;
typedef double         GLdouble;
typedef double         GLclampd;
typedef char           GLchar;

/* ---- primitive / data types ---- */
#define GL_FALSE                 0
#define GL_TRUE                  1
#define GL_POINTS                0x0000
#define GL_LINES                 0x0001
#define GL_LINE_LOOP             0x0002
#define GL_LINE_STRIP            0x0003
#define GL_TRIANGLES             0x0004
#define GL_TRIANGLE_STRIP        0x0005
#define GL_TRIANGLE_FAN          0x0006
#define GL_QUADS                 0x0007
#define GL_QUAD_STRIP            0x0008
#define GL_POLYGON               0x0009
#define GL_BYTE                  0x1400
#define GL_UNSIGNED_BYTE         0x1401
#define GL_SHORT                 0x1402
#define GL_UNSIGNED_SHORT        0x1403
#define GL_INT                   0x1404
#define GL_UNSIGNED_INT          0x1405
#define GL_FLOAT                 0x1406
#define GL_DOUBLE                0x140A

/* ---- blending / comparison ---- */
#define GL_ZERO                        0
#define GL_ONE                         1
#define GL_SRC_COLOR                   0x0300
#define GL_ONE_MINUS_SRC_COLOR         0x0301
#define GL_SRC_ALPHA                   0x0302
#define GL_ONE_MINUS_SRC_ALPHA         0x0303
#define GL_DST_ALPHA                   0x0304
#define GL_ONE_MINUS_DST_ALPHA         0x0305
#define GL_DST_COLOR                   0x0306
#define GL_ONE_MINUS_DST_COLOR         0x0307
#define GL_SRC_ALPHA_SATURATE          0x0308
#define GL_NEVER                       0x0200
#define GL_LESS                        0x0201
#define GL_EQUAL                       0x0202
#define GL_LEQUAL                      0x0203
#define GL_GREATER                     0x0204
#define GL_NOTEQUAL                    0x0205
#define GL_GEQUAL                      0x0206
#define GL_ALWAYS                      0x0207
#define GL_ADD                         0x0104

/* ---- cap bits ---- */
#define GL_CULL_FACE                   0x0B44
#define GL_DEPTH_TEST                  0x0B71
#define GL_STENCIL_TEST                0x0B90
#define GL_ALPHA_TEST                  0x0BC0
#define GL_FOG                         0x0B60
#define GL_BLEND                       0x0BE2
#define GL_SCISSOR_TEST                0x0C11
#define GL_LINE_SMOOTH                 0x0B20
#define GL_POLYGON_OFFSET_FILL         0x8037
#define GL_POLYGON_OFFSET_LINE         0x2A02
#define GL_POLYGON_OFFSET_POINT        0x2A01
#define GL_TEXTURE_2D                  0x0DE1
#define GL_STENCIL_TEST_TWO_SIDE_EXT   0x8910

#define GL_FRONT                       0x0404
#define GL_BACK                        0x0405
#define GL_FRONT_AND_BACK              0x0408
#define GL_CW                          0x0900
#define GL_CCW                         0x0901

#define GL_MODELVIEW                   0x1700
#define GL_PROJECTION                  0x1701
#define GL_TEXTURE                     0x1702
#define GL_MODELVIEW_MATRIX            0x0BA6
#define GL_PROJECTION_MATRIX           0x0BA7
#define GL_TEXTURE_MATRIX              0x0BA8
#define GL_CURRENT_COLOR               0x0B00
#define GL_LINE_WIDTH                  0x0B21
#define GL_POINT_SIZE                  0x0B11
#define GL_DEPTH_RANGE                 0x0B70

/* ---- GetString ---- */
#define GL_VENDOR                      0x1F00
#define GL_RENDERER                    0x1F01
#define GL_VERSION                     0x1F02
#define GL_EXTENSIONS                  0x1F03

/* ---- textures ---- */
#define GL_NEAREST                     0x2600
#define GL_LINEAR                      0x2601
#define GL_NEAREST_MIPMAP_NEAREST      0x2700
#define GL_LINEAR_MIPMAP_NEAREST       0x2701
#define GL_NEAREST_MIPMAP_LINEAR       0x2702
#define GL_LINEAR_MIPMAP_LINEAR        0x2703
#define GL_TEXTURE_MAG_FILTER          0x2800
#define GL_TEXTURE_MIN_FILTER          0x2801
#define GL_TEXTURE_WRAP_S              0x2802
#define GL_TEXTURE_WRAP_T              0x2803
#define GL_REPEAT                      0x2901
#define GL_CLAMP_TO_EDGE               0x812F
#define GL_MAX_TEXTURE_SIZE            0x0D33
#define GL_MAX_TEXTURE_UNITS_ARB       0x84E2
#define GL_TEXTURE_BINDING_2D          0x8069
#define GL_TEXTURE_ENV                 0x2300
#define GL_TEXTURE_ENV_MODE            0x2200
#define GL_TEXTURE_ENV_COLOR           0x2201
#define GL_MODULATE                    0x2100
#define GL_DECAL                       0x2101
#define GL_REPLACE                     0x1E01
#define GL_BLEND                       0x0BE2
#define GL_ADD_TEXTURE                 0x0104

/* texture formats */
#define GL_RED                         0x1903
#define GL_ALPHA                       0x1906
#define GL_RGB                         0x1907
#define GL_RGBA                        0x1908
#define GL_LUMINANCE                   0x1909
#define GL_LUMINANCE_ALPHA             0x190A
#define GL_DEPTH_COMPONENT             0x1902
#define GL_BGR                         0x80E0
#define GL_BGRA                        0x80E1
#define GL_UNSIGNED_SHORT_5_6_5        0x8363
#define GL_UNSIGNED_SHORT_4_4_4_4      0x8033
#define GL_UNSIGNED_SHORT_5_5_5_1      0x8034

/* multitexture */
#define GL_TEXTURE0_ARB                0x84C0
#define GL_TEXTURE1_ARB                0x84C1
#define GL_TEXTURE2_ARB                0x84C2
#define GL_TEXTURE3_ARB                0x84C3

/* ARB/EXT texture env combine */
#define GL_TEXTURE_ENV_MODE            0x2200
#define GL_COMBINE_ARB                 0x8570
#define GL_COMBINE_RGB_ARB             0x8571
#define GL_COMBINE_ALPHA_ARB           0x8572
#define GL_RGB_SCALE_ARB               0x8573
#define GL_ADD_SIGNED_ARB              0x8574
#define GL_INTERPOLATE_ARB             0x8575
#define GL_CONSTANT_ARB                0x8576
#define GL_PRIMARY_COLOR_ARB           0x8577
#define GL_PREVIOUS_ARB                0x8578
#define GL_SOURCE0_RGB_ARB             0x8580
#define GL_SOURCE1_RGB_ARB             0x8581
#define GL_SOURCE2_RGB_ARB             0x8582
#define GL_SOURCE0_ALPHA_ARB           0x8588
#define GL_SOURCE1_ALPHA_ARB           0x8589
#define GL_SOURCE2_ALPHA_ARB           0x858A
#define GL_OPERAND0_RGB_ARB            0x8590
#define GL_OPERAND1_RGB_ARB            0x8591
#define GL_OPERAND2_RGB_ARB            0x8592
#define GL_OPERAND0_ALPHA_ARB          0x8598
#define GL_OPERAND1_ALPHA_ARB          0x8599
#define GL_OPERAND2_ALPHA_ARB          0x859A
#define GL_ALPHA_SCALE                 0x0D1C
#define GL_SUBTRACT_ARB                0x84E7
#define GL_DOT3_RGB_ARB                0x86AE
#define GL_DOT3_RGBA_ARB               0x86AF
#define GL_ONE_MINUS_SRC_COLOR         0x0301
#define GL_SRC_ALPHA                   0x0302

/* fog */
#define GL_FOG_MODE                    0x2600
#define GL_FOG_COLOR                   0x0B66
#define GL_FOG_DENSITY                 0x0B62
#define GL_FOG_START                   0x0B63
#define GL_FOG_END                     0x0B64
#define GL_FOG_HINT                    0x0C54
#define GL_EXP                         0x0800
#define GL_EXP2                        0x0801
#define GL_DONT_CARE                   0x1100
#define GL_FASTEST                     0x1101
#define GL_NICEST                      0x1102
#define GL_LINE_SMOOTH_HINT            0x0C52
#define GL_PERSPECTIVE_CORRECTION_HINT 0x0C50

/* pixel store */
#define GL_UNPACK_ALIGNMENT            0x0CF5
#define GL_PACK_ALIGNMENT              0x0D05
#define GL_UNPACK_ROW_LENGTH           0x0CF2

/* clears / buffers */
#define GL_COLOR_BUFFER_BIT            0x00004000
#define GL_DEPTH_BUFFER_BIT            0x00000100
#define GL_STENCIL_BUFFER_BIT          0x00000400

/* stencil */
#define GL_KEEP                        0x1E00
#define GL_INCR                        0x1E02
#define GL_DECR                        0x1E03
#define GL_INVERT                      0x150A
#define GL_INCR_WRAP                   0x8507
#define GL_DECR_WRAP                   0x8508
#define GL_INCR_WRAP_EXT               0x8507
#define GL_DECR_WRAP_EXT               0x8508

/* polygon mode / shade */
#define GL_POINT                       0x1B00
#define GL_LINE                        0x1B01
#define GL_FILL                        0x1B02
#define GL_FLAT                        0x1D00
#define GL_SMOOTH                      0x1D01

/* client arrays */
#define GL_VERTEX_ARRAY                0x8074
#define GL_NORMAL_ARRAY                0x8075
#define GL_COLOR_ARRAY                 0x8076
#define GL_TEXTURE_COORD_ARRAY         0x8078

/* display lists */
#define GL_COMPILE                     0x1300
#define GL_COMPILE_AND_EXECUTE         0x1301

/* anisotropic */
#define GL_TEXTURE_MAX_ANISOTROPY_EXT      0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT  0x84FF
#define GL_VIEWPORT                        0x0BA2

/* ---- functions ---- */
void glEnable(GLenum cap);
void glDisable(GLenum cap);
GLboolean glIsEnabled(GLenum cap);

void glClear(GLbitfield mask);
void glClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a);
void glClearDepth(GLclampd depth);
void glClearStencil(GLint s);
void glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a);
void glDepthMask(GLboolean flag);
void glDepthFunc(GLenum func);
void glDepthRange(GLclampd nearVal, GLclampd farVal);
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h);
void glScissor(GLint x, GLint y, GLsizei w, GLsizei h);
void glCullFace(GLenum mode);
void glFrontFace(GLenum mode);
void glShadeModel(GLenum mode);
void glHint(GLenum target, GLenum mode);
void glLineWidth(GLfloat width);
void glPolygonMode(GLenum face, GLenum mode);
void glPolygonOffset(GLfloat factor, GLfloat units);
void glBlendFunc(GLenum sfactor, GLenum dfactor);
void glAlphaFunc(GLenum func, GLclampf ref);

void glStencilFunc(GLenum func, GLint ref, GLuint mask);
void glStencilOp(GLenum sfail, GLenum dpfail, GLenum dppass);
void glStencilMask(GLuint mask);
void glClearStencil(GLint s);
void glActiveStencilFaceEXT(GLenum face);
void glStencilOpSeparateATI(GLenum face, GLenum sfail, GLenum dpfail, GLenum dppass);
void glStencilFuncSeparateATI(GLenum frontFunc, GLenum backFunc, GLint ref, GLuint mask);

void glMatrixMode(GLenum mode);
void glLoadIdentity(void);
void glLoadMatrixf(const GLfloat *m);
void glMultMatrixf(const GLfloat *m);
void glPushMatrix(void);
void glPopMatrix(void);
void glTranslatef(GLfloat x, GLfloat y, GLfloat z);
void glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z);
void glScalef(GLfloat x, GLfloat y, GLfloat z);
void glFrustum(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble nearVal, GLdouble farVal);
void glOrtho(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble nearVal, GLdouble farVal);

void glGetFloatv(GLenum pname, GLfloat *params);
void glGetIntegerv(GLenum pname, GLint *params);
void glGetBooleanv(GLenum pname, GLboolean *params);
const GLubyte *glGetString(GLenum name);

void glGenTextures(GLsizei n, GLuint *textures);
void glDeleteTextures(GLsizei n, const GLuint *textures);
void glBindTexture(GLenum target, GLuint texture);
GLboolean glIsTexture(GLuint texture);
void glTexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height,
                  GLint border, GLenum format, GLenum type, const void *pixels);
void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height,
                     GLenum format, GLenum type, const void *pixels);
void glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                         GLint x, GLint y, GLsizei width, GLsizei height);
void glTexParameteri(GLenum target, GLenum pname, GLint param);
void glTexParameterf(GLenum target, GLenum pname, GLfloat param);
void glTexParameterfv(GLenum target, GLenum pname, const GLfloat *params);
void glGetTexImage(GLenum target, GLint level, GLenum format, GLenum type, void *pixels);
void glPixelStorei(GLenum pname, GLint param);
void glActiveTextureARB(GLenum texture);
void glClientActiveTextureARB(GLenum texture);
void glTexEnvi(GLenum target, GLenum pname, GLint param);
void glTexEnvf(GLenum target, GLenum pname, GLfloat param);
void glTexEnvfv(GLenum target, GLenum pname, const GLfloat *params);

void glFogf(GLenum pname, GLfloat param);
void glFogi(GLenum pname, GLint param);
void glFogfv(GLenum pname, const GLfloat *params);

/* immediate mode */
void glBegin(GLenum mode);
void glEnd(void);
void glVertex2d(GLdouble x, GLdouble y);
void glVertex2f(GLfloat x, GLfloat y);
void glVertex3f(GLfloat x, GLfloat y, GLfloat z);
void glVertex3d(GLdouble x, GLdouble y, GLdouble z);
void glVertex3fv(const GLfloat *v);
void glVertex2fv(const GLfloat *v);
void glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w);
void glColor3f(GLfloat r, GLfloat g, GLfloat b);
void glColor3d(GLdouble r, GLdouble g, GLdouble b);
void glColor3ub(GLubyte r, GLubyte g, GLubyte b);
void glColor3ubv(const GLubyte *v);
void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a);
void glColor4ubv(const GLubyte *v);
void glTexCoord2f(GLfloat s, GLfloat t);
void glTexCoord2i(GLint s, GLint t);
void glTexCoord2d(GLdouble s, GLdouble t);
void glTexCoord3f(GLfloat s, GLfloat t, GLfloat r);
void glMultiTexCoord2fARB(GLenum target, GLfloat s, GLfloat t);
void glMultiTexCoord3fARB(GLenum target, GLfloat s, GLfloat t, GLfloat r);
void glMultiTexCoord2f(GLenum target, GLfloat s, GLfloat t);
void glMultiTexCoord3f(GLenum target, GLfloat s, GLfloat t, GLfloat r);
void glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz);

/* vertex arrays */
void glEnableClientState(GLenum array);
void glDisableClientState(GLenum array);
void glVertexPointer(GLint size, GLenum type, GLsizei stride, const void *pointer);
void glColorPointer(GLint size, GLenum type, GLsizei stride, const void *pointer);
void glNormalPointer(GLenum type, GLsizei stride, const void *pointer);
void glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void *pointer);
void glDrawArrays(GLenum mode, GLint first, GLsizei count);
void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices);
void glDrawRangeElementsEXT(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void *indices);
void glMultiDrawArraysEXT(GLenum mode, const GLint *first, const GLsizei *count, GLsizei primcount);
void glMultiDrawElementsEXT(GLenum mode, const GLsizei *count, GLenum type, const void *const *indices, GLsizei primcount);

/* readback */
void glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels);

/* display lists */
GLuint glGenLists(GLsizei range);
void glNewList(GLuint list, GLenum mode);
void glEndList(void);
void glCallList(GLuint list);
void glDeleteLists(GLuint list, GLsizei range);

/* extension typedefs used by AssaultCube */
typedef void (*PFNGLACTIVETEXTUREARBPROC)(GLenum texture);
typedef void (*PFNGLCLIENTACTIVETEXTUREARBPROC)(GLenum texture);
typedef void (*PFNGLMULTITEXCOORD2FARBPROC)(GLenum target, GLfloat s, GLfloat t);
typedef void (*PFNGLMULTITEXCOORD3FARBPROC)(GLenum target, GLfloat s, GLfloat t, GLfloat r);
typedef void (*PFNGLMULTIDRAWARRAYSEXTPROC)(GLenum mode, const GLint *first, const GLsizei *count, GLsizei primcount);
typedef void (*PFNGLMULTIDRAWELEMENTSEXTPROC)(GLenum mode, const GLsizei *count, GLenum type, const void *const *indices, GLsizei primcount);
typedef void (*PFNGLDRAWRANGEELEMENTSEXTPROC)(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void *indices);
typedef void (*PFNGLACTIVESTENCILFACEEXTPROC)(GLenum face);
typedef void (*PFNGLSTENCILOPSEPARATEATIPROC)(GLenum face, GLenum sfail, GLenum dpfail, GLenum dppass);
typedef void (*PFNGLSTENCILFUNCSEPARATEATIPROC)(GLenum frontFunc, GLenum backFunc, GLint ref, GLuint mask);

/* entry points AC also references by name through the _ aliases */
void glDrawRangeElements(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void *indices);
void glMultiDrawArrays(GLenum mode, const GLint *first, const GLsizei *count, GLsizei primcount);
void glMultiDrawElements(GLenum mode, const GLsizei *count, GLenum type, const void *const *indices, GLsizei primcount);
void glActiveTexture(GLenum texture);
void glClientActiveTexture(GLenum texture);

void AC_GL1_Reset(void);

#ifdef __cplusplus
}
#endif

#endif /* AC_OHOS_GL1_H */
