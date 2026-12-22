// OpenGL 1.x fixed-function compatibility layer implemented over OpenGL ES 3.0.
// GLES3 entry points are resolved at runtime (eglGetProcAddress) so that our own
// gl* exported symbols never clash with the platform library.

#include "gl1.h"

#include <EGL/egl.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <unordered_map>
#include <algorithm>

extern "C" void AC_DBG(const char *fmt, ...);

/* ---- extra GLES3 enums (not present in gl1.h) ---- */
#define G3_ARRAY_BUFFER                 0x8892
#define G3_STATIC_DRAW                  0x88E4
#define G3_STREAM_DRAW                  0x88E0
#define G3_VERTEX_SHADER                0x8B31
#define G3_FRAGMENT_SHADER              0x8B30
#define G3_COMPILE_STATUS               0x8B81
#define G3_LINK_STATUS                  0x8B82
#define G3_INFO_LOG_LENGTH              0x8B84
#define G3_TEXTURE0                     0x84C0
#define G3_TEXTURE1                     0x84C1
#define G3_R8                           0x8229
#define G3_RG8                          0x822B
#define G3_RGB8                         0x8051
#define G3_RGBA8                        0x8058
#define G3_RG                           0x8227
#define G3_FRAMEBUFFER                  0x8D40
#define G3_COLOR_ATTACHMENT0            0x8CE0
#define G3_FRAMEBUFFER_COMPLETE         0x8CD5
#define G3_DEPTH_COMPONENT24            0x81A6
#define G3_DEPTH_COMPONENT16            0x81A5
#define G3_DEPTH24_STENCIL8             0x88F0
#define G3_NO_ERROR                     0

typedef ptrdiff_t GLsizeiptr_;
typedef ptrdiff_t GLintptr_;

/* ---- GLES3 function pointer types ---- */
typedef void (*P_Enable)(GLenum);
typedef void (*P_Disable)(GLenum);
typedef GLboolean (*P_IsEnabled)(GLenum);
typedef void (*P_Clear)(GLbitfield);
typedef void (*P_ClearColor)(GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (*P_ClearDepthf)(GLfloat);
typedef void (*P_ClearStencil)(GLint);
typedef void (*P_ColorMask)(GLboolean, GLboolean, GLboolean, GLboolean);
typedef void (*P_DepthMask)(GLboolean);
typedef void (*P_DepthFunc)(GLenum);
typedef void (*P_DepthRangef)(GLfloat, GLfloat);
typedef void (*P_Viewport)(GLint, GLint, GLsizei, GLsizei);
typedef void (*P_Scissor)(GLint, GLint, GLsizei, GLsizei);
typedef void (*P_CullFace)(GLenum);
typedef void (*P_FrontFace)(GLenum);
typedef void (*P_LineWidth)(GLfloat);
typedef void (*P_PolygonOffset)(GLfloat, GLfloat);
typedef void (*P_BlendFunc)(GLenum, GLenum);
typedef void (*P_StencilFuncSeparate)(GLenum, GLenum, GLint, GLuint);
typedef void (*P_StencilOpSeparate)(GLenum, GLenum, GLenum, GLenum);
typedef void (*P_StencilMaskSeparate)(GLenum, GLuint);
typedef void (*P_GetIntegerv)(GLenum, GLint *);
typedef void (*P_GetFloatv)(GLenum, GLfloat *);
typedef void (*P_GetBooleanv)(GLenum, GLboolean *);
typedef const GLubyte *(*P_GetString)(GLenum);
typedef GLenum (*P_GetError)(void);
typedef void (*P_PixelStorei)(GLenum, GLint);
typedef void (*P_ActiveTexture)(GLenum);
typedef void (*P_GenTextures)(GLsizei, GLuint *);
typedef void (*P_DeleteTextures)(GLsizei, const GLuint *);
typedef void (*P_BindTexture)(GLenum, GLuint);
typedef GLboolean (*P_IsTexture)(GLuint);
typedef void (*P_TexParameteri)(GLenum, GLenum, GLint);
typedef void (*P_TexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
typedef void (*P_TexSubImage2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
typedef void (*P_CopyTexSubImage2D)(GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei);
typedef void (*P_ReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
typedef void (*P_GenBuffers)(GLsizei, GLuint *);
typedef void (*P_DeleteBuffers)(GLsizei, const GLuint *);
typedef void (*P_BindBuffer)(GLenum, GLuint);
typedef void (*P_BufferData)(GLenum, GLsizeiptr_, const void *, GLenum);
typedef void (*P_BufferSubData)(GLenum, GLintptr_, GLsizeiptr_, const void *);
typedef void (*P_EnableVertexAttribArray)(GLuint);
typedef void (*P_DisableVertexAttribArray)(GLuint);
typedef void (*P_VertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
typedef void (*P_DrawArrays)(GLenum, GLint, GLsizei);
typedef GLuint (*P_CreateShader)(GLenum);
typedef void (*P_ShaderSource)(GLuint, GLsizei, const char *const *, const GLint *);
typedef void (*P_CompileShader)(GLuint);
typedef void (*P_GetShaderiv)(GLuint, GLenum, GLint *);
typedef void (*P_GetShaderInfoLog)(GLuint, GLsizei, GLsizei *, char *);
typedef GLuint (*P_CreateProgram)(void);
typedef void (*P_AttachShader)(GLuint, GLuint);
typedef void (*P_LinkProgram)(GLuint);
typedef void (*P_GetProgramiv)(GLuint, GLenum, GLint *);
typedef void (*P_GetProgramInfoLog)(GLuint, GLsizei, GLsizei *, char *);
typedef void (*P_UseProgram)(GLuint);
typedef void (*P_DeleteShader)(GLuint);
typedef void (*P_DeleteProgram)(GLuint);
typedef GLint (*P_GetUniformLocation)(GLuint, const char *);
typedef void (*P_Uniform1i)(GLint, GLint);
typedef void (*P_Uniform1f)(GLint, GLfloat);
typedef void (*P_Uniform2f)(GLint, GLfloat, GLfloat);
typedef void (*P_Uniform3f)(GLint, GLfloat, GLfloat, GLfloat);
typedef void (*P_Uniform4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (*P_Uniform4fv)(GLint, GLsizei, const GLfloat *);
typedef void (*P_UniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat *);
typedef void (*P_GenFramebuffers)(GLsizei, GLuint *);
typedef void (*P_BindFramebuffer)(GLenum, GLuint);
typedef void (*P_FramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef GLenum (*P_CheckFramebufferStatus)(GLenum);
typedef void (*P_DeleteFramebuffers)(GLsizei, const GLuint *);

struct GlesFns {
  P_Enable Enable; P_Disable Disable; P_IsEnabled IsEnabled;
  P_Clear Clear; P_ClearColor ClearColor; P_ClearDepthf ClearDepthf; P_ClearStencil ClearStencil;
  P_ColorMask ColorMask; P_DepthMask DepthMask; P_DepthFunc DepthFunc; P_DepthRangef DepthRangef;
  P_Viewport Viewport; P_Scissor Scissor; P_CullFace CullFace; P_FrontFace FrontFace;
  P_LineWidth LineWidth; P_PolygonOffset PolygonOffset; P_BlendFunc BlendFunc;
  P_StencilFuncSeparate StencilFuncSeparate; P_StencilOpSeparate StencilOpSeparate;
  P_StencilMaskSeparate StencilMaskSeparate;
  P_GetIntegerv GetIntegerv; P_GetFloatv GetFloatv; P_GetBooleanv GetBooleanv;
  P_GetString GetString; P_GetError GetError; P_PixelStorei PixelStorei;
  P_ActiveTexture ActiveTexture;
  P_GenTextures GenTextures; P_DeleteTextures DeleteTextures; P_BindTexture BindTexture;
  P_IsTexture IsTexture; P_TexParameteri TexParameteri; P_TexImage2D TexImage2D;
  P_TexSubImage2D TexSubImage2D; P_CopyTexSubImage2D CopyTexSubImage2D; P_ReadPixels ReadPixels;
  P_GenBuffers GenBuffers; P_DeleteBuffers DeleteBuffers; P_BindBuffer BindBuffer;
  P_BufferData BufferData; P_BufferSubData BufferSubData;
  P_EnableVertexAttribArray EnableVertexAttribArray; P_DisableVertexAttribArray DisableVertexAttribArray;
  P_VertexAttribPointer VertexAttribPointer; P_DrawArrays DrawArrays;
  P_CreateShader CreateShader; P_ShaderSource ShaderSource; P_CompileShader CompileShader;
  P_GetShaderiv GetShaderiv; P_GetShaderInfoLog GetShaderInfoLog;
  P_CreateProgram CreateProgram; P_AttachShader AttachShader; P_LinkProgram LinkProgram;
  P_GetProgramiv GetProgramiv; P_GetProgramInfoLog GetProgramInfoLog; P_UseProgram UseProgram;
  P_DeleteShader DeleteShader; P_DeleteProgram DeleteProgram;
  P_GetUniformLocation GetUniformLocation;
  P_Uniform1i Uniform1i; P_Uniform1f Uniform1f; P_Uniform2f Uniform2f; P_Uniform3f Uniform3f;
  P_Uniform4f Uniform4f; P_Uniform4fv Uniform4fv; P_UniformMatrix4fv UniformMatrix4fv;
  P_GenFramebuffers GenFramebuffers; P_BindFramebuffer BindFramebuffer;
  P_FramebufferTexture2D FramebufferTexture2D; P_CheckFramebufferStatus CheckFramebufferStatus;
  P_DeleteFramebuffers DeleteFramebuffers;
};
static GlesFns gles;

static void *get_gles_proc(const char *name) {
  void *p = (void *)eglGetProcAddress(name);
  if (!p) {
    static void *h = NULL;
    if (!h) h = dlopen("libGLESv3.so", RTLD_NOW | RTLD_GLOBAL);
    if (h) p = dlsym(h, name);
  }
  return p;
}

#define LOAD_GLES(f) gles.f = (P_##f)get_gles_proc("gl" #f)

/* ------------------------------------------------------------------ */
/* math                                                                */
/* ------------------------------------------------------------------ */

static void mat_identity(float *m) {
  memset(m, 0, 64);
  m[0] = m[5] = m[10] = m[15] = 1.0f;
}
// out = a * b (column-major)
static void mat_mul(float *out, const float *a, const float *b) {
  float t[16];
  for (int c = 0; c < 4; c++) {
    for (int r = 0; r < 4; r++) {
      t[c * 4 + r] = a[0 * 4 + r] * b[c * 4 + 0] + a[1 * 4 + r] * b[c * 4 + 1] +
                     a[2 * 4 + r] * b[c * 4 + 2] + a[3 * 4 + r] * b[c * 4 + 3];
    }
  }
  memcpy(out, t, 64);
}

/* ------------------------------------------------------------------ */
/* internal state                                                      */
/* ------------------------------------------------------------------ */

struct Vtx {
  float x, y, z;
  float r, g, b, a;
  float s0, t0, r0, q0;
  float s1, t1, r1, q1;
};

struct CombineState {
  GLenum rgbOp, alphaOp;
  GLenum srcRgb[3], srcAlpha[3];
  GLenum opRgb[3], opAlpha[3];
  float scaleRgb, scaleAlpha;
};

struct TexEnvState {
  GLenum mode;
  float color[4];
  CombineState c;
};

struct ArrState {
  bool enabled;
  GLint size;
  GLenum type;
  GLsizei stride;
  const void *ptr;
};

struct TexObj {
  GLuint glesId;
  int fmt; // 0=rgb(a), 1=luminance, 2=luminance_alpha, 3=alpha
  int w, h;
};

// matrices
static float mv[16], prj[16], texMat[2][16];
static float mvStack[32][16]; static int mvDepth = 1;
static float prjStack[16][16]; static int prjDepth = 1;
static float texStack[2][8][16]; static int texDepth[2] = {1, 1};
static GLenum matrixMode = GL_MODELVIEW;

// units
static int activeUnit = 0;
static int clientUnit = 0;
static bool texEnabled[2] = {false, false};
static TexEnvState envState[2];
static GLuint boundTex[2] = {0, 0};
static GLuint dummyTex = 0;

// texture objects
static std::unordered_map<GLuint, TexObj> texObjs;
static GLuint nextTexId = 1;

// cap state
static bool capBlend = false, capDepthTest = false, capCull = false, capScissor = false;
static bool capStencil = false, capPolyFill = false, capPolyLine = false, capPolyPoint = false;
static bool capFog = false, capAlphaTest = false, capLineSmooth = false;
static bool twoSideStencil = false;
static GLenum blendSrc = GL_ONE, blendDst = GL_ZERO;
static GLenum depthFunc_ = GL_LESS;
static GLboolean depthMask_ = GL_TRUE;
static GLboolean colorMask_[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
static GLenum cullFace_ = GL_BACK;
static GLenum frontFace_ = GL_CCW;
static float clearColor_[4] = {0, 0, 0, 0};
static float clearDepth_ = 1.0f;
static GLint clearStencil_ = 0;
static GLenum alphaFunc_ = GL_ALWAYS;
static float alphaRef_ = 0.0f;
static GLenum fogMode_ = GL_EXP;
static float fogColor_[4] = {0, 0, 0, 0};
static float fogDensity_ = 1.0f, fogStart_ = 0.0f, fogEnd_ = 1.0f;
static float polyFactor_ = 0.0f, polyUnits_ = 0.0f;
static float lineWidth_ = 1.0f;
static GLenum fillMode_ = GL_FILL;
static GLint viewport_[4] = {0, 0, 1280, 720};
static GLint scissor_[4] = {0, 0, 1280, 720};
static GLint unpackAlign_ = 4, packAlign_ = 4;

// stencil state
static GLenum sFuncF = GL_ALWAYS, sFuncB = GL_ALWAYS;
static GLint sRef = 0;
static GLuint sMask = 0xFFFFFFFFu;
static GLenum sFailF = GL_KEEP, sDpfailF = GL_KEEP, sDppassF = GL_KEEP;
static GLenum sFailB = GL_KEEP, sDpfailB = GL_KEEP, sDppassB = GL_KEEP;
static GLuint sWriteMaskF = 0xFFFFFFFFu, sWriteMaskB = 0xFFFFFFFFu;
static int activeStencilFace = 0; // 0 front, 1 back

// current values
static float curColor[4] = {1, 1, 1, 1};
static float curTex[2][4] = {{0, 0, 0, 1}, {0, 0, 0, 1}};

// client arrays
static ArrState vtxArr = {false, 3, GL_FLOAT, 0, NULL};
static ArrState colArr = {false, 4, GL_FLOAT, 0, NULL};
static ArrState nrmArr = {false, 3, GL_FLOAT, 0, NULL};
static ArrState texArr[2] = {
  {false, 2, GL_FLOAT, 0, NULL},
  {false, 2, GL_FLOAT, 0, NULL},
};

// immediate mode
static bool inBegin = false;
static GLenum immMode = GL_TRIANGLES;
static std::vector<Vtx> immVerts;

// display lists
struct DLBatch {
  GLenum mode; // GLES-compatible primitive mode
  std::vector<Vtx> verts;
};
struct DLItem {
  std::vector<DLBatch> batches;
};
static std::unordered_map<GLuint, DLItem> dlists;
static GLuint nextListId = 1;
static bool recActive = false;
static GLuint recListId = 0;

// VBO
static GLuint vboVerts = 0;
static size_t vboCap = 0;
static GLuint prog = 0;
static bool inited = false;

// scratch buffers
static std::vector<Vtx> tmpFetch;
static std::vector<Vtx> tmpConvert;
static std::vector<unsigned int> tmpIdx;

/* shader uniform locations */
struct ULocs {
  GLint uMVP, uMV, uTexMat0, uTexMat1;
  GLint uTex0, uTex1, uFmt0, uFmt1, uEn0, uEn1;
  GLint uMode0, uMode1;
  GLint uOpR0, uOpR1, uOpA0, uOpA1;
  GLint uR00, uR01, uR02, uR10, uR11, uR12;
  GLint uA00, uA01, uA02, uA10, uA11, uA12;
  GLint uScR0, uScR1, uScA0, uScA1;
  GLint uCol0, uCol1;
  GLint uAlphaTest, uAlphaFunc, uAlphaRef;
  GLint uFogEn, uFogMode, uFogColor, uFogStart, uFogEnd, uFogDensity;
};
static ULocs ul;

/* ------------------------------------------------------------------ */
/* shaders                                                             */
/* ------------------------------------------------------------------ */

static const char *VS_SRC =
  "#version 300 es\n"
  "layout(location=0) in vec3 aPos;\n"
  "layout(location=1) in vec4 aColor;\n"
  "layout(location=2) in vec4 aUV0;\n"
  "layout(location=3) in vec4 aUV1;\n"
  "uniform mat4 uMVP;\n"
  "uniform mat4 uMV;\n"
  "uniform mat4 uTexMat0;\n"
  "uniform mat4 uTexMat1;\n"
  "out vec4 vColor;\n"
  "out vec4 vUV0;\n"
  "out vec4 vUV1;\n"
  "out float vFogDepth;\n"
  "void main() {\n"
  "  vColor = aColor;\n"
  "  vUV0 = uTexMat0 * aUV0;\n"
  "  vUV1 = uTexMat1 * aUV1;\n"
  "  vec4 eye = uMV * vec4(aPos, 1.0);\n"
  "  vFogDepth = abs(eye.z);\n"
  "  gl_Position = uMVP * vec4(aPos, 1.0);\n"
  "}\n";

static const char *FS_SRC =
  "#version 300 es\n"
  "precision highp float;\n"
  "precision highp int;\n"
  "in vec4 vColor;\n"
  "in vec4 vUV0;\n"
  "in vec4 vUV1;\n"
  "in float vFogDepth;\n"
  "uniform sampler2D uTex0;\n"
  "uniform sampler2D uTex1;\n"
  "uniform int uFmt0, uFmt1, uEn0, uEn1;\n"
  "uniform int uMode0, uMode1;\n"
  "uniform int uOpR0, uOpR1, uOpA0, uOpA1;\n"
  "uniform int uR00, uR01, uR02, uR10, uR11, uR12;\n"
  "uniform int uA00, uA01, uA02, uA10, uA11, uA12;\n"
  "uniform float uScR0, uScR1, uScA0, uScA1;\n"
  "uniform vec4 uCol0, uCol1;\n"
  "uniform int uAlphaTest, uAlphaFunc;\n"
  "uniform float uAlphaRef;\n"
  "uniform int uFogEn, uFogMode;\n"
  "uniform vec4 uFogColor;\n"
  "uniform float uFogStart, uFogEnd, uFogDensity;\n"
  "out vec4 fragColor;\n"
  "vec4 fetchTex(int fmt, sampler2D t, vec2 st) {\n"
  "  vec4 c = texture(t, st);\n"
  "  if (fmt == 1) return vec4(c.rrr, 1.0);\n"
  "  if (fmt == 2) return vec4(c.rrr, c.g);\n"
  "  if (fmt == 3) return vec4(0.0, 0.0, 0.0, c.r);\n"
  "  return c;\n"
  "}\n"
  "vec4 pickSrc(int code, vec4 T, vec4 P, vec4 K, vec4 prim) {\n"
  "  int s = code & 3;\n"
  "  if (s == 0) return T;\n"
  "  if (s == 1) return P;\n"
  "  if (s == 2) return K;\n"
  "  return prim;\n"
  "}\n"
  "vec3 rgbArg(int code, vec4 T, vec4 P, vec4 K, vec4 prim) {\n"
  "  vec4 s = pickSrc(code, T, P, K, prim);\n"
  "  int o = code >> 2;\n"
  "  if (o == 0) return s.rgb;\n"
  "  if (o == 1) return 1.0 - s.rgb;\n"
  "  if (o == 2) return s.aaa;\n"
  "  return 1.0 - s.aaa;\n"
  "}\n"
  "float aArg(int code, vec4 T, vec4 P, vec4 K, vec4 prim) {\n"
  "  vec4 s = pickSrc(code, T, P, K, prim);\n"
  "  int o = code >> 2;\n"
  "  if (o == 0) return s.a;\n"
  "  return 1.0 - s.a;\n"
  "}\n"
  "vec3 combRgb(int op, vec3 a0, vec3 a1, vec3 a2) {\n"
  "  if (op == 0) return a0;\n"
  "  if (op == 1) return a0 * a1;\n"
  "  if (op == 2) return a0 + a1;\n"
  "  if (op == 3) return a0 + a1 - 0.5;\n"
  "  if (op == 4) return a0 * a2 + a1 * (1.0 - a2);\n"
  "  if (op == 5) return a0 - a1;\n"
  "  return vec3(dot(a0 - 0.5, a1 - 0.5) * 4.0);\n"
  "}\n"
  "float combA(int op, float a0, float a1, float a2) {\n"
  "  if (op == 0) return a0;\n"
  "  if (op == 1) return a0 * a1;\n"
  "  if (op == 2) return a0 + a1;\n"
  "  if (op == 3) return a0 + a1 - 0.5;\n"
  "  if (op == 4) return a0 * a2 + a1 * (1.0 - a2);\n"
  "  if (op == 5) return a0 - a1;\n"
  "  return a0;\n"
  "}\n"
  "vec4 doStage(int mode, int fmt, sampler2D tex, vec4 uvw, vec4 prev, vec4 prim,\n"
  "             vec4 K, int opR, int opA, int r0, int r1, int r2, int a0, int a1, int a2,\n"
  "             float scR, float scA) {\n"
  "  if (mode == 0) return prev;\n"
  "  float w = abs(uvw.w) < 1e-8 ? 1.0 : uvw.w;\n"
  "  vec4 T = fetchTex(fmt, tex, uvw.xy / w);\n"
  "  if (mode == 1) return vec4(prev.rgb * T.rgb, prev.a * T.a);\n"
  "  if (mode == 2) return vec4(T.rgb, T.a);\n"
  "  if (mode == 3) return vec4(prev.rgb + T.rgb, prev.a * T.a);\n"
  "  if (mode == 4) return vec4(prev.rgb * (1.0 - T.a) + T.rgb * T.a, prev.a);\n"
  "  if (mode == 5) return vec4(prev.rgb * (1.0 - T.rgb) + K.rgb * T.rgb, prev.a * T.a);\n"
  "  vec3 rgb = combRgb(opR, rgbArg(r0, T, prev, K, prim), rgbArg(r1, T, prev, K, prim), rgbArg(r2, T, prev, K, prim));\n"
  "  float a = combA(opA, aArg(a0, T, prev, K, prim), aArg(a1, T, prev, K, prim), aArg(a2, T, prev, K, prim));\n"
  "  return vec4(clamp(rgb * scR, 0.0, 1.0), clamp(a * scA, 0.0, 1.0));\n"
  "}\n"
  "void main() {\n"
  "  vec4 prim = vColor;\n"
  "  vec4 c = prim;\n"
  "  if (uEn0 == 1)\n"
  "    c = doStage(uMode0, uFmt0, uTex0, vUV0, prim, prim, uCol0, uOpR0, uOpA0, uR00, uR01, uR02, uA00, uA01, uA02, uScR0, uScA0);\n"
  "  if (uEn1 == 1)\n"
  "    c = doStage(uMode1, uFmt1, uTex1, vUV1, c, prim, uCol1, uOpR1, uOpA1, uR10, uR11, uR12, uA10, uA11, uA12, uScR1, uScA1);\n"
  "  if (uAlphaTest == 1) {\n"
  "    float a = c.a;\n"
  "    bool pass = true;\n"
  "    if (uAlphaFunc == 0) pass = false;\n"
  "    else if (uAlphaFunc == 1) pass = a < uAlphaRef;\n"
  "    else if (uAlphaFunc == 2) pass = a == uAlphaRef;\n"
  "    else if (uAlphaFunc == 3) pass = a <= uAlphaRef;\n"
  "    else if (uAlphaFunc == 4) pass = a > uAlphaRef;\n"
  "    else if (uAlphaFunc == 5) pass = a != uAlphaRef;\n"
  "    else if (uAlphaFunc == 6) pass = a >= uAlphaRef;\n"
  "    if (!pass) discard;\n"
  "  }\n"
  "  vec3 rgb = c.rgb;\n"
  "  if (uFogEn == 1) {\n"
  "    float f;\n"
  "    if (uFogMode == 0) {\n"
  "      f = clamp((uFogEnd - vFogDepth) / (uFogEnd - uFogStart), 0.0, 1.0);\n"
  "    } else if (uFogMode == 1) {\n"
  "      f = clamp(exp(-uFogDensity * vFogDepth), 0.0, 1.0);\n"
  "    } else {\n"
  "      float d = uFogDensity * vFogDepth;\n"
  "      f = clamp(exp(-d * d), 0.0, 1.0);\n"
  "    }\n"
  "    rgb = mix(uFogColor.rgb, rgb, f);\n"
  "  }\n"
  "  fragColor = vec4(rgb, c.a);\n"
  "}\n";

/* ------------------------------------------------------------------ */
/* helpers                                                             */
/* ------------------------------------------------------------------ */

static int map_fmt_from_gl(GLenum format) {
  switch (format) {
    case GL_LUMINANCE: return 1;
    case GL_LUMINANCE_ALPHA: return 2;
    case GL_ALPHA: return 3;
    default: return 0;
  }
}

static void map_upload_format(GLenum format, GLint *internal, GLenum *fmt) {
  switch (format) {
    case GL_LUMINANCE: *internal = G3_R8; *fmt = GL_RED; break;
    case GL_ALPHA: *internal = G3_R8; *fmt = GL_RED; break;
    case GL_LUMINANCE_ALPHA: *internal = G3_RG8; *fmt = G3_RG; break;
    case GL_RGB: *internal = G3_RGB8; *fmt = GL_RGB; break;
    case GL_RGBA: *internal = G3_RGBA8; *fmt = GL_RGBA; break;
    default: *internal = G3_RGBA8; *fmt = GL_RGBA; break;
  }
}

static void bind_unit_gles(int unit, GLuint tex) {
  gles.ActiveTexture(G3_TEXTURE0 + unit);
  gles.BindTexture(GL_TEXTURE_2D, tex);
}

static void apply_state() {
  // raster caps
  if (capBlend) { gles.Enable(GL_BLEND); gles.BlendFunc(blendSrc, blendDst); }
  else gles.Disable(GL_BLEND);
  if (capDepthTest) { gles.Enable(GL_DEPTH_TEST); } else gles.Disable(GL_DEPTH_TEST);
  gles.DepthFunc(depthFunc_);
  gles.DepthMask(depthMask_);
  gles.ColorMask(colorMask_[0], colorMask_[1], colorMask_[2], colorMask_[3]);
  if (capCull) { gles.Enable(GL_CULL_FACE); gles.CullFace(cullFace_); gles.FrontFace(frontFace_); }
  else gles.Disable(GL_CULL_FACE);
  if (capScissor) gles.Enable(GL_SCISSOR_TEST); else gles.Disable(GL_SCISSOR_TEST);
  gles.Viewport(viewport_[0], viewport_[1], viewport_[2], viewport_[3]);
  gles.Scissor(scissor_[0], scissor_[1], scissor_[2], scissor_[3]);
  if (capPolyFill || capPolyLine || capPolyPoint) {
    gles.Enable(GL_POLYGON_OFFSET_FILL);
    gles.PolygonOffset(polyFactor_, polyUnits_);
  } else gles.Disable(GL_POLYGON_OFFSET_FILL);
  gles.LineWidth(lineWidth_ < 1.0f ? 1.0f : lineWidth_);

  if (capStencil) {
    gles.Enable(GL_STENCIL_TEST);
    if (twoSideStencil) {
      gles.StencilFuncSeparate(GL_FRONT, sFuncF, sRef, sMask);
      gles.StencilFuncSeparate(GL_BACK, sFuncB, sRef, sMask);
      gles.StencilOpSeparate(GL_FRONT, sFailF, sDpfailF, sDppassF);
      gles.StencilOpSeparate(GL_BACK, sFailB, sDpfailB, sDppassB);
      gles.StencilMaskSeparate(GL_FRONT, sWriteMaskF);
      gles.StencilMaskSeparate(GL_BACK, sWriteMaskB);
    } else {
      gles.StencilFuncSeparate(GL_FRONT_AND_BACK, sFuncF, sRef, sMask);
      gles.StencilOpSeparate(GL_FRONT_AND_BACK, sFailF, sDpfailF, sDppassF);
      gles.StencilMaskSeparate(GL_FRONT_AND_BACK, sWriteMaskF);
    }
  } else {
    gles.Disable(GL_STENCIL_TEST);
  }
}

static int env_mode_code(GLenum m) {
  switch (m) {
    case GL_MODULATE: return 1;
    case GL_REPLACE: return 2;
    case GL_ADD: return 3;
    case GL_DECAL: return 4;
    case GL_BLEND: return 5;
    case GL_COMBINE_ARB: return 6;
    default: return 1;
  }
}
static int comb_op_code(GLenum o) {
  switch (o) {
    case GL_REPLACE: return 0;
    case GL_MODULATE: return 1;
    case GL_ADD: return 2;
    case GL_ADD_SIGNED_ARB: return 3;
    case GL_INTERPOLATE_ARB: return 4;
    case GL_SUBTRACT_ARB: return 5;
    case GL_DOT3_RGB_ARB: case GL_DOT3_RGBA_ARB: return 6;
    default: return 1;
  }
}
static int src_code(GLenum s) {
  switch (s) {
    case GL_TEXTURE: return 0;
    case GL_PREVIOUS_ARB: return 1;
    case GL_CONSTANT_ARB: return 2;
    case GL_PRIMARY_COLOR_ARB: return 3;
    default: return 0;
  }
}
static int operand_code(GLenum o) {
  switch (o) {
    case GL_SRC_COLOR: return 0;
    case GL_ONE_MINUS_SRC_COLOR: return 1;
    case GL_SRC_ALPHA: return 2;
    case GL_ONE_MINUS_SRC_ALPHA: return 3;
    default: return 0;
  }
}
static int alpha_operand_code(GLenum o) {
  switch (o) {
    case GL_SRC_ALPHA: return 0;
    case GL_ONE_MINUS_SRC_ALPHA: return 1;
    default: return 0;
  }
}
static int alpha_func_code(GLenum f) {
  switch (f) {
    case GL_NEVER: return 0;
    case GL_LESS: return 1;
    case GL_EQUAL: return 2;
    case GL_LEQUAL: return 3;
    case GL_GREATER: return 4;
    case GL_NOTEQUAL: return 5;
    case GL_GEQUAL: return 6;
    default: return 7; // ALWAYS
  }
}
static int fog_mode_code(GLenum m) {
  switch (m) {
    case GL_LINEAR: return 0;
    case GL_EXP: return 1;
    case GL_EXP2: return 2;
    default: return 1;
  }
}

static void set_uniforms() {
  float mvp[16];
  mat_mul(mvp, prj, mv);
  gles.UseProgram(prog);
  gles.UniformMatrix4fv(ul.uMVP, 1, GL_FALSE, mvp);
  gles.UniformMatrix4fv(ul.uMV, 1, GL_FALSE, mv);
  gles.UniformMatrix4fv(ul.uTexMat0, 1, GL_FALSE, texMat[0]);
  gles.UniformMatrix4fv(ul.uTexMat1, 1, GL_FALSE, texMat[1]);

  for (int u = 0; u < 2; u++) {
    TexEnvState &e = envState[u];
    int en = texEnabled[u] ? 1 : 0;
    int mode = en ? env_mode_code(e.mode) : 0;
    int fmt = 0;
    GLuint boundId = boundTex[u];
    if (boundId) {
      std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(boundId);
      if (it != texObjs.end()) fmt = it->second.fmt < 0 ? 0 : it->second.fmt;
    }
    int r0 = (src_code(e.c.srcRgb[0]) & 3) | (operand_code(e.c.opRgb[0]) << 2);
    int r1 = (src_code(e.c.srcRgb[1]) & 3) | (operand_code(e.c.opRgb[1]) << 2);
    int r2 = (src_code(e.c.srcRgb[2]) & 3) | (operand_code(e.c.opRgb[2]) << 2);
    int a0 = (src_code(e.c.srcAlpha[0]) & 3) | (alpha_operand_code(e.c.opAlpha[0]) << 2);
    int a1 = (src_code(e.c.srcAlpha[1]) & 3) | (alpha_operand_code(e.c.opAlpha[1]) << 2);
    int a2 = (src_code(e.c.srcAlpha[2]) & 3) | (alpha_operand_code(e.c.opAlpha[2]) << 2);
    int opR = comb_op_code(e.c.rgbOp);
    int opA = comb_op_code(e.c.alphaOp);
    if (u == 0) {
      gles.Uniform1i(ul.uEn0, en); gles.Uniform1i(ul.uFmt0, fmt); gles.Uniform1i(ul.uMode0, mode);
      gles.Uniform1i(ul.uOpR0, opR); gles.Uniform1i(ul.uOpA0, opA);
      gles.Uniform1i(ul.uR00, r0); gles.Uniform1i(ul.uR01, r1); gles.Uniform1i(ul.uR02, r2);
      gles.Uniform1i(ul.uA00, a0); gles.Uniform1i(ul.uA01, a1); gles.Uniform1i(ul.uA02, a2);
      gles.Uniform1f(ul.uScR0, e.c.scaleRgb); gles.Uniform1f(ul.uScA0, e.c.scaleAlpha);
      gles.Uniform4fv(ul.uCol0, 1, e.color);
      GLuint t = (en && boundId && texObjs.count(boundId)) ? texObjs[boundId].glesId : dummyTex;
      bind_unit_gles(0, t);
    } else {
      gles.Uniform1i(ul.uEn1, en); gles.Uniform1i(ul.uFmt1, fmt); gles.Uniform1i(ul.uMode1, mode);
      gles.Uniform1i(ul.uOpR1, opR); gles.Uniform1i(ul.uOpA1, opA);
      gles.Uniform1i(ul.uR10, r0); gles.Uniform1i(ul.uR11, r1); gles.Uniform1i(ul.uR12, r2);
      gles.Uniform1i(ul.uA10, a0); gles.Uniform1i(ul.uA11, a1); gles.Uniform1i(ul.uA12, a2);
      gles.Uniform1f(ul.uScR1, e.c.scaleRgb); gles.Uniform1f(ul.uScA1, e.c.scaleAlpha);
      gles.Uniform4fv(ul.uCol1, 1, e.color);
      GLuint t = (en && boundId && texObjs.count(boundId)) ? texObjs[boundId].glesId : dummyTex;
      bind_unit_gles(1, t);
    }
  }
  gles.Uniform1i(ul.uTex0, 0);
  gles.Uniform1i(ul.uTex1, 1);

  gles.Uniform1i(ul.uAlphaTest, capAlphaTest ? 1 : 0);
  gles.Uniform1i(ul.uAlphaFunc, alpha_func_code(alphaFunc_));
  gles.Uniform1f(ul.uAlphaRef, alphaRef_);

  gles.Uniform1i(ul.uFogEn, capFog ? 1 : 0);
  gles.Uniform1i(ul.uFogMode, fog_mode_code(fogMode_));
  gles.Uniform4fv(ul.uFogColor, 1, fogColor_);
  gles.Uniform1f(ul.uFogStart, fogStart_);
  gles.Uniform1f(ul.uFogEnd, fogEnd_);
  gles.Uniform1f(ul.uFogDensity, fogDensity_);
}

/* ------------------------------------------------------------------ */
/* primitive conversion / rasterization                                */
/* ------------------------------------------------------------------ */

static void draw_converted(GLenum mode, const Vtx *verts, int count);

static void convert_primitive(const Vtx *in, int n, GLenum mode,
                              std::vector<Vtx> &out, GLenum *outMode) {
  out.clear();
  if (n <= 0) { *outMode = GL_TRIANGLES; return; }
  if (mode == GL_QUADS) {
    for (int i = 0; i + 3 < n; i += 4) {
      out.push_back(in[i]); out.push_back(in[i + 1]); out.push_back(in[i + 2]);
      out.push_back(in[i]); out.push_back(in[i + 2]); out.push_back(in[i + 3]);
    }
    *outMode = GL_TRIANGLES;
  } else if (mode == GL_QUAD_STRIP) {
    for (int i = 0; i + 3 < n; i += 2) {
      out.push_back(in[i]); out.push_back(in[i + 1]); out.push_back(in[i + 2]);
      out.push_back(in[i + 1]); out.push_back(in[i + 3]); out.push_back(in[i + 2]);
    }
    *outMode = GL_TRIANGLES;
  } else if (mode == GL_POLYGON) {
    for (int i = 1; i + 1 < n; i++) {
      out.push_back(in[0]); out.push_back(in[i]); out.push_back(in[i + 1]);
    }
    *outMode = GL_TRIANGLES;
  } else if (mode == GL_LINE_LOOP) {
    for (int i = 0; i + 1 < n; i++) {
      out.push_back(in[i]); out.push_back(in[i + 1]);
    }
    if (n > 2) { out.push_back(in[n - 1]); out.push_back(in[0]); }
    *outMode = GL_LINES;
  } else {
    out.assign(in, in + n);
    *outMode = mode;
  }
  // wireframe emulation
  if (fillMode_ == GL_LINE && *outMode == GL_TRIANGLES) {
    std::vector<Vtx> lines;
    lines.reserve(out.size() * 2);
    for (size_t i = 0; i + 2 < out.size(); i += 3) {
      lines.push_back(out[i]); lines.push_back(out[i + 1]);
      lines.push_back(out[i + 1]); lines.push_back(out[i + 2]);
      lines.push_back(out[i + 2]); lines.push_back(out[i]);
    }
    out.swap(lines);
    *outMode = GL_LINES;
  }
}

// byteOffset is relative to the start of the currently bound VBO.
static void setup_attribs(size_t byteOffset) {
  const unsigned char *p = (const unsigned char *)byteOffset;
  gles.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vtx), p + offsetof(Vtx, x));
  gles.VertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vtx), p + offsetof(Vtx, r));
  gles.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vtx), p + offsetof(Vtx, s0));
  gles.VertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vtx), p + offsetof(Vtx, s1));
}

static void gl1_report_err(const char *stage, GLenum mode, int count) {
  if (!gles.GetError) return;
  GLenum err = gles.GetError();
  if (!err) return;
  static int logged = 0;
  if (logged < 12) {
    logged++;
    AC_DBG("gl1: err 0x%x stage=%s mode=0x%x cnt=%d blend=%d(%x,%x) dep=%d(%x) cm=%d%d%d%d cull=%d(%x,%x) sc=%d(%d,%d,%d,%d) st=%d(%d,%d) vp=%d,%d,%d,%d lw=%.1f poly=%d(%.1f,%.1f) fog=%d at=%d(%x,%.2f) te=%d,%d ut=%d",
      err, stage, mode, count,
      (int)capBlend, (unsigned)blendSrc, (unsigned)blendDst,
      (int)capDepthTest, (unsigned)depthFunc_,
      (int)colorMask_[0], (int)colorMask_[1], (int)colorMask_[2], (int)colorMask_[3],
      (int)capCull, (unsigned)cullFace_, (unsigned)frontFace_,
      (int)capScissor, scissor_[0], scissor_[1], scissor_[2], scissor_[3],
      (int)capStencil, (int)twoSideStencil, sRef,
      viewport_[0], viewport_[1], viewport_[2], viewport_[3],
      lineWidth_, (int)(capPolyFill || capPolyLine || capPolyPoint), polyFactor_, polyUnits_,
      (int)capFog, (int)capAlphaTest, (unsigned)alphaFunc_, alphaRef_,
      (int)texEnabled[0], (int)texEnabled[1], activeUnit);
  }
}

// Upload the full vertex array once and draw range [first, first+count).
static void upload_and_draw_range(const Vtx *verts, size_t total, GLenum mode, int first, int count) {
  if (count <= 0) return;
  gles.BindBuffer(G3_ARRAY_BUFFER, vboVerts);
  size_t bytes = total * sizeof(Vtx);
  if (bytes > vboCap) {
    gles.BufferData(G3_ARRAY_BUFFER, (GLsizeiptr_)bytes, NULL, G3_STREAM_DRAW);
    vboCap = bytes;
  }
  // orphan + upload
  gles.BufferData(G3_ARRAY_BUFFER, (GLsizeiptr_)bytes, verts, G3_STREAM_DRAW);
  apply_state();
  set_uniforms();
  setup_attribs((size_t)first * sizeof(Vtx));
  gles.DrawArrays(mode, 0, count);
  gl1_report_err("draw", mode, count);
}

static void draw_converted(GLenum mode, const Vtx *verts, int count) {
  if (count <= 0) return;
  if (recActive) {
    DLItem &dl = dlists[recListId];
    DLBatch b;
    b.mode = mode;
    b.verts.assign(verts, verts + count);
    dl.batches.push_back(std::move(b));
    return;
  }
  upload_and_draw_range(verts, (size_t)count, mode, 0, count);
}

// draw CPU vertex list, converting primitive mode if needed
static void draw_cpu_verts(const Vtx *verts, int count, GLenum mode) {
  if (count <= 0) return;
  GLenum gmode;
  convert_primitive(verts, count, mode, tmpConvert, &gmode);
  if (!tmpConvert.empty()) draw_converted(gmode, &tmpConvert[0], (int)tmpConvert.size());
}

/* ------------------------------------------------------------------ */
/* vertex fetching                                                     */
/* ------------------------------------------------------------------ */

static double read_comp(const unsigned char *p, GLenum type) {
  switch (type) {
    case GL_BYTE: return (double)(*(const GLbyte *)p);
    case GL_UNSIGNED_BYTE: return (double)(*(const GLubyte *)p);
    case GL_SHORT: return (double)(*(const short *)p);
    case GL_UNSIGNED_SHORT: return (double)(*(const unsigned short *)p);
    case GL_INT: return (double)(*(const int *)p);
    case GL_UNSIGNED_INT: return (double)(*(const unsigned int *)p);
    case GL_FLOAT: return (double)(*(const float *)p);
    case GL_DOUBLE: return *(const double *)p;
    default: return 0.0;
  }
}

static float read_color_comp(const unsigned char *p, GLenum type) {
  switch (type) {
    case GL_UNSIGNED_BYTE: return (float)(*(const GLubyte *)p) / 255.0f;
    case GL_BYTE: { float v = (float)(*(const GLbyte *)p) / 127.0f; return v < -1.0f ? -1.0f : v; }
    case GL_UNSIGNED_SHORT: return (float)(*(const unsigned short *)p) / 65535.0f;
    case GL_SHORT: { float v = (float)(*(const short *)p) / 32767.0f; return v < -1.0f ? -1.0f : v; }
    case GL_UNSIGNED_INT: return (float)((double)(*(const unsigned int *)p) / 4294967295.0);
    case GL_INT: { double v = (double)(*(const int *)p) / 2147483647.0; if (v < -1.0) v = -1.0; return (float)v; }
    case GL_FLOAT: return *(const float *)p;
    case GL_DOUBLE: return (float)*(const double *)p;
    default: return 1.0f;
  }
}

static int type_size(GLenum type) {
  switch (type) {
    case GL_BYTE: case GL_UNSIGNED_BYTE: return 1;
    case GL_SHORT: case GL_UNSIGNED_SHORT: return 2;
    case GL_INT: case GL_UNSIGNED_INT: case GL_FLOAT: return 4;
    case GL_DOUBLE: return 8;
    default: return 4;
  }
}

static void read_attrib(const ArrState &a, int index, double *out, int maxComp) {
  const unsigned char *base = (const unsigned char *)a.ptr;
  int ts = type_size(a.type);
  int stride = a.stride ? a.stride : a.size * ts;
  const unsigned char *p = base + (size_t)stride * (size_t)index;
  for (int i = 0; i < maxComp; i++) {
    if (i < a.size) out[i] = read_comp(p + i * ts, a.type);
    else out[i] = 0.0;
  }
  if (maxComp >= 4) {
    if (a.size == 2) { out[2] = 0.0; out[3] = 1.0; }
    else if (a.size == 3) { out[3] = 1.0; }
  }
}

static void fetch_vertex(int index, Vtx *out) {
  memset(out, 0, sizeof(Vtx));
  if (vtxArr.enabled && vtxArr.ptr) {
    const unsigned char *p = (const unsigned char *)vtxArr.ptr +
      (size_t)(vtxArr.stride ? vtxArr.stride : vtxArr.size * type_size(vtxArr.type)) * (size_t)index;
    int ts = type_size(vtxArr.type);
    double x = read_comp(p, vtxArr.type);
    double y = vtxArr.size > 1 ? read_comp(p + ts, vtxArr.type) : 0.0;
    double z = vtxArr.size > 2 ? read_comp(p + ts * 2, vtxArr.type) : 0.0;
    out->x = (float)x; out->y = (float)y; out->z = (float)z;
  }
  if (colArr.enabled && colArr.ptr) {
    const unsigned char *p = (const unsigned char *)colArr.ptr +
      (size_t)(colArr.stride ? colArr.stride : colArr.size * type_size(colArr.type)) * (size_t)index;
    int ts = type_size(colArr.type);
    float r = read_color_comp(p, colArr.type);
    float g = colArr.size > 1 ? read_color_comp(p + ts, colArr.type) : 0.0f;
    float b = colArr.size > 2 ? read_color_comp(p + ts * 2, colArr.type) : 0.0f;
    float a = colArr.size > 3 ? read_color_comp(p + ts * 3, colArr.type) : 1.0f;
    out->r = r; out->g = g; out->b = b; out->a = a;
  } else {
    out->r = curColor[0]; out->g = curColor[1]; out->b = curColor[2]; out->a = curColor[3];
  }
  for (int u = 0; u < 2; u++) {
    float *dst = u == 0 ? &out->s0 : &out->s1;
    if (texArr[u].enabled && texArr[u].ptr) {
      const unsigned char *p = (const unsigned char *)texArr[u].ptr +
        (size_t)(texArr[u].stride ? texArr[u].stride : texArr[u].size * type_size(texArr[u].type)) * (size_t)index;
      int ts = type_size(texArr[u].type);
      double s = read_comp(p, texArr[u].type);
      double t = texArr[u].size > 1 ? read_comp(p + ts, texArr[u].type) : 0.0;
      double r = texArr[u].size > 2 ? read_comp(p + ts * 2, texArr[u].type) : 0.0;
      double q = texArr[u].size > 3 ? read_comp(p + ts * 3, texArr[u].type) : 1.0;
      dst[0] = (float)s; dst[1] = (float)t; dst[2] = (float)r; dst[3] = (float)q;
    } else {
      dst[0] = curTex[u][0]; dst[1] = curTex[u][1]; dst[2] = curTex[u][2]; dst[3] = curTex[u][3];
    }
  }
}

static unsigned int read_index(const unsigned char *base, size_t i, GLenum type) {
  switch (type) {
    case GL_UNSIGNED_BYTE: return base[i];
    case GL_UNSIGNED_SHORT: return ((const unsigned short *)base)[i];
    case GL_UNSIGNED_INT: return ((const unsigned int *)base)[i];
    default: return 0;
  }
}

/* ------------------------------------------------------------------ */
/* init                                                                */
/* ------------------------------------------------------------------ */

static GLuint compile_shader(GLenum type, const char *src) {
  GLuint s = gles.CreateShader(type);
  gles.ShaderSource(s, 1, &src, NULL);
  gles.CompileShader(s);
  GLint ok = 0;
  gles.GetShaderiv(s, G3_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[1024];
    GLsizei n = 0;
    gles.GetShaderInfoLog(s, sizeof(log) - 1, &n, log);
    log[n] = 0;
    AC_DBG("gl1: shader type=0x%x compile failed: %s", type, log);
  }
  return s;
}

static void cpu_state_defaults() {
  mat_identity(mv); mat_identity(prj);
  mat_identity(texMat[0]); mat_identity(texMat[1]);
  mat_identity(mvStack[0]); mat_identity(prjStack[0]);
  mat_identity(texStack[0][0]); mat_identity(texStack[1][0]);
  mvDepth = 1; prjDepth = 1;
  texDepth[0] = texDepth[1] = 1;
  matrixMode = GL_MODELVIEW;

  activeUnit = 0;
  clientUnit = 0;
  texEnabled[0] = texEnabled[1] = false;
  boundTex[0] = boundTex[1] = 0;
  for (int u = 0; u < 2; u++) {
    TexEnvState &e = envState[u];
    memset(&e, 0, sizeof(e));
    e.mode = GL_MODULATE;
    e.c.rgbOp = GL_MODULATE; e.c.alphaOp = GL_MODULATE;
    e.c.srcRgb[0] = GL_TEXTURE; e.c.srcRgb[1] = GL_PREVIOUS_ARB; e.c.srcRgb[2] = GL_CONSTANT_ARB;
    e.c.srcAlpha[0] = GL_TEXTURE; e.c.srcAlpha[1] = GL_PREVIOUS_ARB; e.c.srcAlpha[2] = GL_CONSTANT_ARB;
    e.c.opRgb[0] = GL_SRC_COLOR; e.c.opRgb[1] = GL_SRC_COLOR; e.c.opRgb[2] = GL_SRC_COLOR;
    e.c.opAlpha[0] = GL_SRC_ALPHA; e.c.opAlpha[1] = GL_SRC_ALPHA; e.c.opAlpha[2] = GL_SRC_ALPHA;
    e.c.scaleRgb = 1.0f; e.c.scaleAlpha = 1.0f;
  }

  capBlend = capDepthTest = capCull = capScissor = false;
  capStencil = capPolyFill = capPolyLine = capPolyPoint = false;
  capFog = capAlphaTest = capLineSmooth = false;
  twoSideStencil = false;
  blendSrc = GL_ONE; blendDst = GL_ZERO;
  depthFunc_ = GL_LESS; depthMask_ = GL_TRUE;
  colorMask_[0] = colorMask_[1] = colorMask_[2] = colorMask_[3] = GL_TRUE;
  cullFace_ = GL_BACK; frontFace_ = GL_CCW;
  clearColor_[0] = clearColor_[1] = clearColor_[2] = clearColor_[3] = 0.0f;
  clearDepth_ = 1.0f; clearStencil_ = 0;
  alphaFunc_ = GL_ALWAYS; alphaRef_ = 0.0f;
  fogMode_ = GL_EXP; fogColor_[0] = fogColor_[1] = fogColor_[2] = fogColor_[3] = 0.0f;
  fogDensity_ = 1.0f; fogStart_ = 0.0f; fogEnd_ = 1.0f;
  polyFactor_ = 0.0f; polyUnits_ = 0.0f; lineWidth_ = 1.0f; fillMode_ = GL_FILL;
  viewport_[0] = 0; viewport_[1] = 0; viewport_[2] = 1280; viewport_[3] = 720;
  scissor_[0] = 0; scissor_[1] = 0; scissor_[2] = 1280; scissor_[3] = 720;
  unpackAlign_ = 4; packAlign_ = 4;
  sFuncF = sFuncB = GL_ALWAYS; sRef = 0; sMask = 0xFFFFFFFFu;
  sFailF = sDpfailF = sDppassF = GL_KEEP;
  sFailB = sDpfailB = sDppassB = GL_KEEP;
  sWriteMaskF = sWriteMaskB = 0xFFFFFFFFu; activeStencilFace = 0;

  curColor[0] = curColor[1] = curColor[2] = curColor[3] = 1.0f;
  for (int u = 0; u < 2; u++) {
    curTex[u][0] = curTex[u][1] = curTex[u][2] = 0.0f; curTex[u][3] = 1.0f;
  }

  vtxArr.enabled = colArr.enabled = nrmArr.enabled = false;
  texArr[0].enabled = texArr[1].enabled = false;
  vtxArr.size = 3; vtxArr.type = GL_FLOAT; vtxArr.stride = 0; vtxArr.ptr = NULL;
  colArr.size = 4; colArr.type = GL_FLOAT; colArr.stride = 0; colArr.ptr = NULL;
  nrmArr.size = 3; nrmArr.type = GL_FLOAT; nrmArr.stride = 0; nrmArr.ptr = NULL;
  for (int u = 0; u < 2; u++) {
    texArr[u].size = 2; texArr[u].type = GL_FLOAT; texArr[u].stride = 0; texArr[u].ptr = NULL;
  }

  inBegin = false; immMode = GL_TRIANGLES; immVerts.clear();
  tmpFetch.clear(); tmpConvert.clear(); tmpIdx.clear();
}

// Must be called whenever the EGL context is recreated (SDL window reset).
extern "C" void AC_GL1_Reset(void) {
  inited = false;
  prog = 0;
  vboVerts = 0; vboCap = 0;
  dummyTex = 0;
  texObjs.clear(); nextTexId = 1;
  dlists.clear(); nextListId = 1;
  recActive = false; recListId = 0;
  cpu_state_defaults();
}

static void ensure_init() {
  if (inited) return;
  inited = true;

  LOAD_GLES(Enable); LOAD_GLES(Disable); LOAD_GLES(IsEnabled);
  LOAD_GLES(Clear); LOAD_GLES(ClearColor); LOAD_GLES(ClearDepthf); LOAD_GLES(ClearStencil);
  LOAD_GLES(ColorMask); LOAD_GLES(DepthMask); LOAD_GLES(DepthFunc); LOAD_GLES(DepthRangef);
  LOAD_GLES(Viewport); LOAD_GLES(Scissor); LOAD_GLES(CullFace); LOAD_GLES(FrontFace);
  LOAD_GLES(LineWidth); LOAD_GLES(PolygonOffset); LOAD_GLES(BlendFunc);
  LOAD_GLES(StencilFuncSeparate); LOAD_GLES(StencilOpSeparate); LOAD_GLES(StencilMaskSeparate);
  LOAD_GLES(GetIntegerv); LOAD_GLES(GetFloatv); LOAD_GLES(GetBooleanv);
  LOAD_GLES(GetString); LOAD_GLES(GetError); LOAD_GLES(PixelStorei);
  LOAD_GLES(ActiveTexture);
  LOAD_GLES(GenTextures); LOAD_GLES(DeleteTextures); LOAD_GLES(BindTexture);
  LOAD_GLES(IsTexture); LOAD_GLES(TexParameteri); LOAD_GLES(TexImage2D);
  LOAD_GLES(TexSubImage2D); LOAD_GLES(CopyTexSubImage2D); LOAD_GLES(ReadPixels);
  LOAD_GLES(GenBuffers); LOAD_GLES(DeleteBuffers); LOAD_GLES(BindBuffer);
  LOAD_GLES(BufferData); LOAD_GLES(BufferSubData);
  LOAD_GLES(EnableVertexAttribArray); LOAD_GLES(DisableVertexAttribArray);
  LOAD_GLES(VertexAttribPointer); LOAD_GLES(DrawArrays);
  LOAD_GLES(CreateShader); LOAD_GLES(ShaderSource); LOAD_GLES(CompileShader);
  LOAD_GLES(GetShaderiv); LOAD_GLES(GetShaderInfoLog);
  LOAD_GLES(CreateProgram); LOAD_GLES(AttachShader); LOAD_GLES(LinkProgram);
  LOAD_GLES(GetProgramiv); LOAD_GLES(GetProgramInfoLog); LOAD_GLES(UseProgram);
  LOAD_GLES(DeleteShader); LOAD_GLES(DeleteProgram);
  LOAD_GLES(GetUniformLocation);
  LOAD_GLES(Uniform1i); LOAD_GLES(Uniform1f); LOAD_GLES(Uniform2f); LOAD_GLES(Uniform3f);
  LOAD_GLES(Uniform4f); LOAD_GLES(Uniform4fv); LOAD_GLES(UniformMatrix4fv);
  LOAD_GLES(GenFramebuffers); LOAD_GLES(BindFramebuffer);
  LOAD_GLES(FramebufferTexture2D); LOAD_GLES(CheckFramebufferStatus);
  LOAD_GLES(DeleteFramebuffers);

  // default matrix + state
  cpu_state_defaults();

  // shaders
  GLuint vs = compile_shader(G3_VERTEX_SHADER, VS_SRC);
  GLuint fs = compile_shader(G3_FRAGMENT_SHADER, FS_SRC);
  prog = gles.CreateProgram();
  gles.AttachShader(prog, vs);
  gles.AttachShader(prog, fs);
  gles.LinkProgram(prog);
  GLint ok = 0;
  gles.GetProgramiv(prog, G3_LINK_STATUS, &ok);
  if (!ok) {
    char log[1024];
    GLsizei n = 0;
    gles.GetProgramInfoLog(prog, sizeof(log) - 1, &n, log);
    log[n] = 0;
    AC_DBG("gl1: program link failed: %s", log);
  }
  gles.DeleteShader(vs);
  gles.DeleteShader(fs);

#define ULOC(field, name) ul.field = gles.GetUniformLocation(prog, name)
  ULOC(uMVP, "uMVP"); ULOC(uMV, "uMV"); ULOC(uTexMat0, "uTexMat0"); ULOC(uTexMat1, "uTexMat1");
  ULOC(uTex0, "uTex0"); ULOC(uTex1, "uTex1");
  ULOC(uFmt0, "uFmt0"); ULOC(uFmt1, "uFmt1"); ULOC(uEn0, "uEn0"); ULOC(uEn1, "uEn1");
  ULOC(uMode0, "uMode0"); ULOC(uMode1, "uMode1");
  ULOC(uOpR0, "uOpR0"); ULOC(uOpR1, "uOpR1"); ULOC(uOpA0, "uOpA0"); ULOC(uOpA1, "uOpA1");
  ULOC(uR00, "uR00"); ULOC(uR01, "uR01"); ULOC(uR02, "uR02");
  ULOC(uR10, "uR10"); ULOC(uR11, "uR11"); ULOC(uR12, "uR12");
  ULOC(uA00, "uA00"); ULOC(uA01, "uA01"); ULOC(uA02, "uA02");
  ULOC(uA10, "uA10"); ULOC(uA11, "uA11"); ULOC(uA12, "uA12");
  ULOC(uScR0, "uScR0"); ULOC(uScR1, "uScR1"); ULOC(uScA0, "uScA0"); ULOC(uScA1, "uScA1");
  ULOC(uCol0, "uCol0"); ULOC(uCol1, "uCol1");
  ULOC(uAlphaTest, "uAlphaTest"); ULOC(uAlphaFunc, "uAlphaFunc"); ULOC(uAlphaRef, "uAlphaRef");
  ULOC(uFogEn, "uFogEn"); ULOC(uFogMode, "uFogMode"); ULOC(uFogColor, "uFogColor");
  ULOC(uFogStart, "uFogStart"); ULOC(uFogEnd, "uFogEnd"); ULOC(uFogDensity, "uFogDensity");
#undef ULOC

  // VBO + attrib arrays
  gles.GenBuffers(1, &vboVerts);
  gles.BindBuffer(G3_ARRAY_BUFFER, vboVerts);
  for (GLuint i = 0; i < 4; i++) {
    gles.EnableVertexAttribArray(i);
  }

  // dummy white 1x1 texture
  gles.GenTextures(1, &dummyTex);
  gles.BindTexture(GL_TEXTURE_2D, dummyTex);
  unsigned char white[4] = {255, 255, 255, 255};
  gles.TexImage2D(GL_TEXTURE_2D, 0, G3_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
  gles.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  gles.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  gles.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  gles.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  gles.BindTexture(GL_TEXTURE_2D, 0);
}

/* ------------------------------------------------------------------ */
/* enables                                                             */
/* ------------------------------------------------------------------ */

void glEnable(GLenum cap) {
  ensure_init();
  switch (cap) {
    case GL_TEXTURE_2D: texEnabled[activeUnit] = true; break;
    case GL_BLEND: capBlend = true; break;
    case GL_DEPTH_TEST: capDepthTest = true; break;
    case GL_CULL_FACE: capCull = true; break;
    case GL_SCISSOR_TEST: capScissor = true; break;
    case GL_STENCIL_TEST: capStencil = true; break;
    case GL_POLYGON_OFFSET_FILL: capPolyFill = true; break;
    case GL_POLYGON_OFFSET_LINE: capPolyLine = true; break;
    case GL_POLYGON_OFFSET_POINT: capPolyPoint = true; break;
    case GL_FOG: capFog = true; break;
    case GL_ALPHA_TEST: capAlphaTest = true; break;
    case GL_LINE_SMOOTH: capLineSmooth = true; break;
    case GL_STENCIL_TEST_TWO_SIDE_EXT: twoSideStencil = true; break;
    default: break;
  }
}

void glDisable(GLenum cap) {
  ensure_init();
  switch (cap) {
    case GL_TEXTURE_2D: texEnabled[activeUnit] = false; break;
    case GL_BLEND: capBlend = false; break;
    case GL_DEPTH_TEST: capDepthTest = false; break;
    case GL_CULL_FACE: capCull = false; break;
    case GL_SCISSOR_TEST: capScissor = false; break;
    case GL_STENCIL_TEST: capStencil = false; break;
    case GL_POLYGON_OFFSET_FILL: capPolyFill = false; break;
    case GL_POLYGON_OFFSET_LINE: capPolyLine = false; break;
    case GL_POLYGON_OFFSET_POINT: capPolyPoint = false; break;
    case GL_FOG: capFog = false; break;
    case GL_ALPHA_TEST: capAlphaTest = false; break;
    case GL_LINE_SMOOTH: capLineSmooth = false; break;
    case GL_STENCIL_TEST_TWO_SIDE_EXT:
      twoSideStencil = false;
      sFuncB = sFuncF; sFailB = sFailF; sDpfailB = sDpfailF; sDppassB = sDppassF;
      sWriteMaskB = sWriteMaskF;
      break;
    default: break;
  }
}

GLboolean glIsEnabled(GLenum cap) {
  ensure_init();
  switch (cap) {
    case GL_TEXTURE_2D: return texEnabled[activeUnit];
    case GL_BLEND: return capBlend;
    case GL_DEPTH_TEST: return capDepthTest;
    case GL_CULL_FACE: return capCull;
    case GL_SCISSOR_TEST: return capScissor;
    case GL_STENCIL_TEST: return capStencil;
    case GL_FOG: return capFog;
    case GL_ALPHA_TEST: return capAlphaTest;
    default: return GL_FALSE;
  }
}

/* ------------------------------------------------------------------ */
/* clears / simple state                                               */
/* ------------------------------------------------------------------ */

void glClear(GLbitfield mask) {
  ensure_init();
  gles.Clear(mask);
}

void glClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a) {
  ensure_init();
  clearColor_[0] = r; clearColor_[1] = g; clearColor_[2] = b; clearColor_[3] = a;
  gles.ClearColor(r, g, b, a);
}
void glClearDepth(GLclampd depth) {
  ensure_init();
  clearDepth_ = (float)depth;
  gles.ClearDepthf((GLfloat)depth);
}
void glClearStencil(GLint s) {
  ensure_init();
  clearStencil_ = s;
  gles.ClearStencil(s);
}
void glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) {
  ensure_init();
  colorMask_[0] = r; colorMask_[1] = g; colorMask_[2] = b; colorMask_[3] = a;
  gles.ColorMask(r, g, b, a);
}
void glDepthMask(GLboolean flag) {
  ensure_init();
  depthMask_ = flag;
  gles.DepthMask(flag);
}
void glDepthFunc(GLenum func) {
  ensure_init();
  depthFunc_ = func;
  gles.DepthFunc(func);
}
void glDepthRange(GLclampd nearVal, GLclampd farVal) {
  ensure_init();
  gles.DepthRangef((GLfloat)nearVal, (GLfloat)farVal);
}
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) {
  ensure_init();
  viewport_[0] = x; viewport_[1] = y; viewport_[2] = w; viewport_[3] = h;
  gles.Viewport(x, y, w, h);
}
void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) {
  ensure_init();
  scissor_[0] = x; scissor_[1] = y; scissor_[2] = w; scissor_[3] = h;
  gles.Scissor(x, y, w, h);
}
void glCullFace(GLenum mode) {
  ensure_init();
  cullFace_ = mode;
  gles.CullFace(mode);
}
void glFrontFace(GLenum mode) {
  ensure_init();
  frontFace_ = mode;
  gles.FrontFace(mode);
}
void glShadeModel(GLenum mode) { (void)mode; ensure_init(); }
void glHint(GLenum target, GLenum mode) { (void)target; (void)mode; ensure_init(); }
void glLineWidth(GLfloat width) {
  ensure_init();
  lineWidth_ = width;
  gles.LineWidth(width);
}
void glPolygonMode(GLenum face, GLenum mode) {
  (void)face; ensure_init();
  fillMode_ = mode;
}
void glPolygonOffset(GLfloat factor, GLfloat units) {
  ensure_init();
  polyFactor_ = factor; polyUnits_ = units;
  gles.PolygonOffset(factor, units);
}
void glBlendFunc(GLenum sfactor, GLenum dfactor) {
  ensure_init();
  blendSrc = sfactor; blendDst = dfactor;
  gles.BlendFunc(sfactor, dfactor);
}
void glAlphaFunc(GLenum func, GLclampf ref) {
  ensure_init();
  alphaFunc_ = func; alphaRef_ = ref;
}

/* stencil */
void glStencilFunc(GLenum func, GLint ref, GLuint mask) {
  ensure_init();
  sRef = ref; sMask = mask;
  if (twoSideStencil) {
    if (activeStencilFace == 0) sFuncF = func; else sFuncB = func;
  } else {
    sFuncF = func; sFuncB = func;
  }
}
void glStencilOp(GLenum sfail, GLenum dpfail, GLenum dppass) {
  ensure_init();
  if (twoSideStencil) {
    if (activeStencilFace == 0) { sFailF = sfail; sDpfailF = dpfail; sDppassF = dppass; }
    else { sFailB = sfail; sDpfailB = dpfail; sDppassB = dppass; }
  } else {
    sFailF = sfail; sDpfailF = dpfail; sDppassF = dppass;
    sFailB = sfail; sDpfailB = dpfail; sDppassB = dppass;
  }
}
void glStencilMask(GLuint mask) {
  ensure_init();
  if (twoSideStencil) {
    if (activeStencilFace == 0) sWriteMaskF = mask; else sWriteMaskB = mask;
  } else {
    sWriteMaskF = mask; sWriteMaskB = mask;
  }
}
void glActiveStencilFaceEXT(GLenum face) {
  ensure_init();
  activeStencilFace = (face == GL_BACK) ? 1 : 0;
}
void glStencilOpSeparateATI(GLenum face, GLenum sfail, GLenum dpfail, GLenum dppass) {
  ensure_init();
  if (face == GL_FRONT || face == GL_FRONT_AND_BACK) { sFailF = sfail; sDpfailF = dpfail; sDppassF = dppass; }
  if (face == GL_BACK || face == GL_FRONT_AND_BACK) { sFailB = sfail; sDpfailB = dpfail; sDppassB = dppass; }
}
void glStencilFuncSeparateATI(GLenum frontFunc, GLenum backFunc, GLint ref, GLuint mask) {
  ensure_init();
  sFuncF = frontFunc; sFuncB = backFunc; sRef = ref; sMask = mask;
}

/* ------------------------------------------------------------------ */
/* matrices                                                            */
/* ------------------------------------------------------------------ */

void glMatrixMode(GLenum mode) { matrixMode = mode; }

static float *cur_mat() {
  if (matrixMode == GL_PROJECTION) return prj;
  if (matrixMode == GL_TEXTURE) return texMat[activeUnit];
  return mv;
}

void glLoadIdentity(void) { ensure_init(); mat_identity(cur_mat()); }
void glLoadMatrixf(const GLfloat *m) { ensure_init(); memcpy(cur_mat(), m, 64); }
void glMultMatrixf(const GLfloat *m) {
  ensure_init();
  float *c = cur_mat();
  mat_mul(c, c, m);
}
void glPushMatrix(void) {
  ensure_init();
  if (matrixMode == GL_PROJECTION) {
    if (prjDepth < 16) { memcpy(prjStack[prjDepth], prj, 64); prjDepth++; }
  } else if (matrixMode == GL_TEXTURE) {
    int u = activeUnit;
    if (texDepth[u] < 8) { memcpy(texStack[u][texDepth[u]], texMat[u], 64); texDepth[u]++; }
  } else {
    if (mvDepth < 32) { memcpy(mvStack[mvDepth], mv, 64); mvDepth++; }
  }
}
void glPopMatrix(void) {
  ensure_init();
  if (matrixMode == GL_PROJECTION) {
    if (prjDepth > 1) { prjDepth--; memcpy(prj, prjStack[prjDepth], 64); }
  } else if (matrixMode == GL_TEXTURE) {
    int u = activeUnit;
    if (texDepth[u] > 1) { texDepth[u]--; memcpy(texMat[u], texStack[u][texDepth[u]], 64); }
  } else {
    if (mvDepth > 1) { mvDepth--; memcpy(mv, mvStack[mvDepth], 64); }
  }
}
void glTranslatef(GLfloat x, GLfloat y, GLfloat z) {
  ensure_init();
  float t[16]; mat_identity(t);
  t[12] = x; t[13] = y; t[14] = z;
  float *c = cur_mat();
  mat_mul(c, c, t);
}
void glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z) {
  ensure_init();
  float len = sqrtf(x * x + y * y + z * z);
  if (len <= 1e-8f) return;
  x /= len; y /= len; z /= len;
  float a = angle * (float)M_PI / 180.0f;
  float s = sinf(a), c0 = cosf(a), c = 1.0f - c0;
  float r[16];
  r[0] = x * x * c + c0; r[4] = x * y * c - z * s; r[8] = x * z * c + y * s; r[12] = 0;
  r[1] = y * x * c + z * s; r[5] = y * y * c + c0; r[9] = y * z * c - x * s; r[13] = 0;
  r[2] = x * z * c - y * s; r[6] = y * z * c + x * s; r[10] = z * z * c + c0; r[14] = 0;
  r[3] = 0; r[7] = 0; r[11] = 0; r[15] = 1;
  float *m = cur_mat();
  mat_mul(m, m, r);
}
void glScalef(GLfloat x, GLfloat y, GLfloat z) {
  ensure_init();
  float *m = cur_mat();
  for (int i = 0; i < 4; i++) { m[0 + i] *= x; m[4 + i] *= y; m[8 + i] *= z; }
}
void glFrustum(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top,
               GLdouble nearVal, GLdouble farVal) {
  ensure_init();
  float f[16];
  memset(f, 0, sizeof(f));
  float n = (float)nearVal, fa = (float)farVal;
  f[0] = (float)(2.0 * nearVal / (right - left));
  f[5] = (float)(2.0 * nearVal / (top - bottom));
  f[8] = (float)((right + left) / (right - left));
  f[9] = (float)((top + bottom) / (top - bottom));
  f[10] = -(fa + n) / (fa - n);
  f[11] = -1.0f;
  f[14] = -(2.0f * fa * n) / (fa - n);
  float *m = cur_mat();
  mat_mul(m, m, f);
}
void glOrtho(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top,
             GLdouble nearVal, GLdouble farVal) {
  ensure_init();
  float o[16];
  memset(o, 0, sizeof(o));
  float rl = (float)(right - left), tb = (float)(top - bottom), fnn = (float)(farVal - nearVal);
  o[0] = 2.0f / rl;
  o[5] = 2.0f / tb;
  o[10] = -2.0f / fnn;
  o[12] = -(float)(right + left) / rl;
  o[13] = -(float)(top + bottom) / tb;
  o[14] = -(float)(farVal + nearVal) / fnn;
  o[15] = 1.0f;
  float *m = cur_mat();
  mat_mul(m, m, o);
}

/* ------------------------------------------------------------------ */
/* gets                                                                */
/* ------------------------------------------------------------------ */

void glGetFloatv(GLenum pname, GLfloat *params) {
  ensure_init();
  switch (pname) {
    case GL_CURRENT_COLOR: memcpy(params, curColor, 16); break;
    case GL_LINE_WIDTH: params[0] = lineWidth_; break;
    case GL_MODELVIEW_MATRIX: memcpy(params, mv, 64); break;
    case GL_PROJECTION_MATRIX: memcpy(params, prj, 64); break;
    case GL_TEXTURE_MATRIX: memcpy(params, texMat[activeUnit], 64); break;
    case GL_FOG_COLOR: memcpy(params, fogColor_, 16); break;
    case GL_DEPTH_RANGE: params[0] = 0.0f; params[1] = 1.0f; break;
    default:
      if (gles.GetFloatv) gles.GetFloatv(pname, params);
      break;
  }
}
void glGetIntegerv(GLenum pname, GLint *params) {
  ensure_init();
  switch (pname) {
    case GL_MAX_TEXTURE_SIZE: {
      GLint v = 2048;
      gles.GetIntegerv(GL_MAX_TEXTURE_SIZE, &v);
      params[0] = v;
      break;
    }
    case GL_MAX_TEXTURE_UNITS_ARB: params[0] = 2; break;
    case GL_TEXTURE_BINDING_2D: params[0] = (GLint)boundTex[activeUnit]; break;
    case GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT: {
      GLint v = 1;
      gles.GetIntegerv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &v);
      if (v < 1) v = 1;
      params[0] = v;
      break;
    }
    case GL_VIEWPORT: memcpy(params, viewport_, sizeof(viewport_)); break;
    default: params[0] = 0; break;
  }
}
void glGetBooleanv(GLenum pname, GLboolean *params) {
  ensure_init();
  GLint v = 0;
  glGetIntegerv(pname, &v);
  params[0] = v ? GL_TRUE : GL_FALSE;
}

const GLubyte *glGetString(GLenum name) {
  ensure_init();
  static const char *vendorStr = "AC-OHOS";
  static const char *rendererStr = "AC-GL1-over-GLES3";
  static const char *versionStr = "1.5 AC-OHOS";
  static const char *extStr =
    "GL_ARB_multitexture GL_EXT_texture_env_combine GL_ARB_texture_env_combine "
    "GL_EXT_multi_draw_arrays GL_EXT_draw_range_elements "
    "GL_EXT_stencil_two_side GL_ATI_separate_stencil GL_EXT_stencil_wrap "
    "GL_ARB_fragment_program GL_EXT_texture_filter_anisotropic "
    "GL_EXT_texture_lod_bias GL_ARB_texture_env_add GL_EXT_texture_env_add";
  switch (name) {
    case GL_VENDOR: return (const GLubyte *)vendorStr;
    case GL_RENDERER: return (const GLubyte *)rendererStr;
    case GL_VERSION: return (const GLubyte *)versionStr;
    case GL_EXTENSIONS: return (const GLubyte *)extStr;
    default: return (const GLubyte *)"";
  }
}

/* ------------------------------------------------------------------ */
/* textures                                                            */
/* ------------------------------------------------------------------ */

void glGenTextures(GLsizei n, GLuint *textures) {
  ensure_init();
  for (GLsizei i = 0; i < n; i++) {
    GLuint id = nextTexId++;
    TexObj o;
    gles.GenTextures(1, &o.glesId);
    o.fmt = -1; o.w = 0; o.h = 0;
    // defaults per GL
    gles.BindTexture(GL_TEXTURE_2D, o.glesId);
    gles.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
    gles.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gles.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    gles.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    texObjs[id] = o;
    textures[i] = id;
  }
}

void glDeleteTextures(GLsizei n, const GLuint *textures) {
  ensure_init();
  for (GLsizei i = 0; i < n; i++) {
    GLuint id = textures[i];
    std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(id);
    if (it != texObjs.end()) {
      gles.DeleteTextures(1, &it->second.glesId);
      texObjs.erase(it);
    }
    for (int u = 0; u < 2; u++) if (boundTex[u] == id) boundTex[u] = 0;
  }
}

void glBindTexture(GLenum target, GLuint texture) {
  (void)target;
  ensure_init();
  boundTex[activeUnit] = texture;
  if (texture == 0) {
    bind_unit_gles(activeUnit, 0);
    return;
  }
  std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(texture);
  if (it != texObjs.end()) bind_unit_gles(activeUnit, it->second.glesId);
}

GLboolean glIsTexture(GLuint texture) {
  ensure_init();
  return texObjs.count(texture) ? GL_TRUE : GL_FALSE;
}

void glTexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height,
                  GLint border, GLenum format, GLenum type, const void *pixels) {
  (void)target; (void)internalFormat; (void)border;
  ensure_init();
  GLuint id = boundTex[activeUnit];
  std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(id);
  if (it == texObjs.end()) return;
  TexObj &o = it->second;
  if (o.glesId != dummyTex) bind_unit_gles(activeUnit, o.glesId);
  GLint gint; GLenum gfmt;
  map_upload_format(format, &gint, &gfmt);
  if (level == 0) {
    o.fmt = map_fmt_from_gl(format);
    o.w = width; o.h = height;
  }
  gles.TexImage2D(GL_TEXTURE_2D, level, gint, width, height, 0, gfmt, type, pixels);
}

void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                     GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels) {
  (void)target;
  ensure_init();
  GLuint id = boundTex[activeUnit];
  std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(id);
  if (it == texObjs.end()) return;
  bind_unit_gles(activeUnit, it->second.glesId);
  GLint gint; GLenum gfmt;
  map_upload_format(format, &gint, &gfmt);
  gles.TexSubImage2D(GL_TEXTURE_2D, level, xoffset, yoffset, width, height, gfmt, type, pixels);
}

void glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                         GLint x, GLint y, GLsizei width, GLsizei height) {
  (void)target;
  ensure_init();
  GLuint id = boundTex[activeUnit];
  std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(id);
  if (it == texObjs.end()) return;
  bind_unit_gles(activeUnit, it->second.glesId);
  gles.CopyTexSubImage2D(GL_TEXTURE_2D, level, xoffset, yoffset, x, y, width, height);
}

void glTexParameteri(GLenum target, GLenum pname, GLint param) {
  (void)target;
  ensure_init();
  GLuint id = boundTex[activeUnit];
  std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(id);
  if (it == texObjs.end()) return;
  bind_unit_gles(activeUnit, it->second.glesId);
  gles.TexParameteri(GL_TEXTURE_2D, pname, param);
}
void glTexParameterf(GLenum target, GLenum pname, GLfloat param) {
  glTexParameteri(target, pname, (GLint)param);
}
void glTexParameterfv(GLenum target, GLenum pname, const GLfloat *params) {
  (void)target;
  ensure_init();
  GLuint id = boundTex[activeUnit];
  std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(id);
  if (it == texObjs.end()) return;
  bind_unit_gles(activeUnit, it->second.glesId);
  gles.TexParameteri(GL_TEXTURE_2D, pname, (GLint)params[0]);
}

void glGetTexImage(GLenum target, GLint level, GLenum format, GLenum type, void *pixels) {
  (void)target; (void)type;
  ensure_init();
  GLuint id = boundTex[activeUnit];
  std::unordered_map<GLuint, TexObj>::iterator it = texObjs.find(id);
  if (it == texObjs.end()) return;
  TexObj &o = it->second;
  int w = o.w >> level, h = o.h >> level;
  if (w <= 0 || h <= 0) return;
  std::vector<unsigned char> rgba((size_t)w * h * 4);
  GLuint fbo = 0;
  gles.GenFramebuffers(1, &fbo);
  gles.BindFramebuffer(G3_FRAMEBUFFER, fbo);
  gles.FramebufferTexture2D(G3_FRAMEBUFFER, G3_COLOR_ATTACHMENT0, GL_TEXTURE_2D, o.glesId, level);
  GLint prevPack = packAlign_;
  gles.PixelStorei(GL_PACK_ALIGNMENT, 1);
  if (gles.CheckFramebufferStatus(G3_FRAMEBUFFER) == G3_FRAMEBUFFER_COMPLETE) {
    gles.ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, &rgba[0]);
  }
  gles.PixelStorei(GL_PACK_ALIGNMENT, prevPack);
  gles.BindFramebuffer(G3_FRAMEBUFFER, 0);
  gles.DeleteFramebuffers(1, &fbo);
  unsigned char *dst = (unsigned char *)pixels;
  if (format == GL_RGB) {
    for (int i = 0; i < w * h; i++) {
      dst[i * 3 + 0] = rgba[i * 4 + 0];
      dst[i * 3 + 1] = rgba[i * 4 + 1];
      dst[i * 3 + 2] = rgba[i * 4 + 2];
    }
  } else if (format == GL_RGBA) {
    memcpy(dst, &rgba[0], (size_t)w * h * 4);
  } else if (format == GL_RED || format == GL_ALPHA) {
    for (int i = 0; i < w * h; i++) dst[i] = rgba[i * 4 + (format == GL_RED ? 0 : 3)];
  }
}

void glPixelStorei(GLenum pname, GLint param) {
  ensure_init();
  if (pname == GL_PACK_ALIGNMENT) packAlign_ = param;
  if (pname == GL_UNPACK_ALIGNMENT) unpackAlign_ = param;
  gles.PixelStorei(pname, param);
}

/* multitexture & env */
void glActiveTextureARB(GLenum texture) {
  ensure_init();
  int u = (int)(texture - GL_TEXTURE0_ARB);
  if (u < 0) u = 0; if (u > 1) u = 1;
  activeUnit = u;
}
void glActiveTexture(GLenum texture) { glActiveTextureARB(texture); }
void glClientActiveTextureARB(GLenum texture) {
  ensure_init();
  int u = (int)(texture - GL_TEXTURE0_ARB);
  if (u < 0) u = 0; if (u > 1) u = 1;
  clientUnit = u;
}
void glClientActiveTexture(GLenum texture) { glClientActiveTextureARB(texture); }

static void tex_env_i(GLenum pname, GLint param) {
  TexEnvState &e = envState[activeUnit];
  switch (pname) {
    case GL_TEXTURE_ENV_MODE: e.mode = (GLenum)param; break;
    case GL_COMBINE_RGB_ARB: e.c.rgbOp = (GLenum)param; break;
    case GL_COMBINE_ALPHA_ARB: e.c.alphaOp = (GLenum)param; break;
    case GL_SOURCE0_RGB_ARB: e.c.srcRgb[0] = (GLenum)param; break;
    case GL_SOURCE1_RGB_ARB: e.c.srcRgb[1] = (GLenum)param; break;
    case GL_SOURCE2_RGB_ARB: e.c.srcRgb[2] = (GLenum)param; break;
    case GL_SOURCE0_ALPHA_ARB: e.c.srcAlpha[0] = (GLenum)param; break;
    case GL_SOURCE1_ALPHA_ARB: e.c.srcAlpha[1] = (GLenum)param; break;
    case GL_SOURCE2_ALPHA_ARB: e.c.srcAlpha[2] = (GLenum)param; break;
    case GL_OPERAND0_RGB_ARB: e.c.opRgb[0] = (GLenum)param; break;
    case GL_OPERAND1_RGB_ARB: e.c.opRgb[1] = (GLenum)param; break;
    case GL_OPERAND2_RGB_ARB: e.c.opRgb[2] = (GLenum)param; break;
    case GL_OPERAND0_ALPHA_ARB: e.c.opAlpha[0] = (GLenum)param; break;
    case GL_OPERAND1_ALPHA_ARB: e.c.opAlpha[1] = (GLenum)param; break;
    case GL_OPERAND2_ALPHA_ARB: e.c.opAlpha[2] = (GLenum)param; break;
    case GL_RGB_SCALE_ARB: e.c.scaleRgb = (float)param; break;
    case GL_ALPHA_SCALE: e.c.scaleAlpha = (float)param; break;
    default: break;
  }
}
void glTexEnvi(GLenum target, GLenum pname, GLint param) {
  (void)target;
  ensure_init();
  tex_env_i(pname, param);
}
void glTexEnvf(GLenum target, GLenum pname, GLfloat param) {
  (void)target;
  ensure_init();
  if (pname == GL_RGB_SCALE_ARB) { envState[activeUnit].c.scaleRgb = param; return; }
  if (pname == GL_ALPHA_SCALE) { envState[activeUnit].c.scaleAlpha = param; return; }
  tex_env_i(pname, (GLint)param);
}
void glTexEnvfv(GLenum target, GLenum pname, const GLfloat *params) {
  (void)target;
  ensure_init();
  TexEnvState &e = envState[activeUnit];
  if (pname == GL_TEXTURE_ENV_COLOR) {
    e.color[0] = params[0]; e.color[1] = params[1]; e.color[2] = params[2]; e.color[3] = params[3];
  } else if (pname == GL_RGB_SCALE_ARB) {
    e.c.scaleRgb = params[0];
  } else if (pname == GL_ALPHA_SCALE) {
    e.c.scaleAlpha = params[0];
  }
}

/* fog */
void glFogf(GLenum pname, GLfloat param) {
  ensure_init();
  switch (pname) {
    case GL_FOG_MODE: fogMode_ = (GLenum)(GLint)param; break;
    case GL_FOG_DENSITY: fogDensity_ = param; break;
    case GL_FOG_START: fogStart_ = param; break;
    case GL_FOG_END: fogEnd_ = param; break;
    default: break;
  }
}
void glFogi(GLenum pname, GLint param) {
  ensure_init();
  if (pname == GL_FOG_MODE) fogMode_ = (GLenum)param;
  else if (pname == GL_FOG_DENSITY) fogDensity_ = (float)param;
  else if (pname == GL_FOG_START) fogStart_ = (float)param;
  else if (pname == GL_FOG_END) fogEnd_ = (float)param;
}
void glFogfv(GLenum pname, const GLfloat *params) {
  ensure_init();
  if (pname == GL_FOG_COLOR) {
    memcpy(fogColor_, params, 16);
  } else {
    glFogf(pname, params[0]);
  }
}

/* ------------------------------------------------------------------ */
/* immediate mode                                                      */
/* ------------------------------------------------------------------ */

void glBegin(GLenum mode) {
  ensure_init();
  inBegin = true;
  immMode = mode;
  immVerts.clear();
}
void glEnd(void) {
  ensure_init();
  if (!inBegin) return;
  inBegin = false;
  if (!immVerts.empty()) {
    draw_cpu_verts(&immVerts[0], (int)immVerts.size(), immMode);
    immVerts.clear();
  }
}

static void push_imm_vertex(float x, float y, float z) {
  Vtx v;
  v.x = x; v.y = y; v.z = z;
  v.r = curColor[0]; v.g = curColor[1]; v.b = curColor[2]; v.a = curColor[3];
  v.s0 = curTex[0][0]; v.t0 = curTex[0][1]; v.r0 = curTex[0][2]; v.q0 = curTex[0][3];
  v.s1 = curTex[1][0]; v.t1 = curTex[1][1]; v.r1 = curTex[1][2]; v.q1 = curTex[1][3];
  immVerts.push_back(v);
}

void glVertex2d(GLdouble x, GLdouble y) { push_imm_vertex((float)x, (float)y, 0.0f); }
void glVertex2f(GLfloat x, GLfloat y) { push_imm_vertex(x, y, 0.0f); }
void glVertex3f(GLfloat x, GLfloat y, GLfloat z) { push_imm_vertex(x, y, z); }
void glVertex3d(GLdouble x, GLdouble y, GLdouble z) { push_imm_vertex((float)x, (float)y, (float)z); }
void glVertex3fv(const GLfloat *v) { push_imm_vertex(v[0], v[1], v[2]); }
void glVertex2fv(const GLfloat *v) { push_imm_vertex(v[0], v[1], 0.0f); }
void glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) { (void)w; push_imm_vertex(x, y, z); }

void glColor3f(GLfloat r, GLfloat g, GLfloat b) { curColor[0] = r; curColor[1] = g; curColor[2] = b; curColor[3] = 1.0f; }
void glColor3d(GLdouble r, GLdouble g, GLdouble b) { glColor3f((float)r, (float)g, (float)b); }
void glColor3ub(GLubyte r, GLubyte g, GLubyte b) { glColor3f(r / 255.0f, g / 255.0f, b / 255.0f); }
void glColor3ubv(const GLubyte *v) { glColor3ub(v[0], v[1], v[2]); }
void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { curColor[0] = r; curColor[1] = g; curColor[2] = b; curColor[3] = a; }
void glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a) { glColor4f(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f); }
void glColor4ubv(const GLubyte *v) { glColor4ub(v[0], v[1], v[2], v[3]); }

void glTexCoord2f(GLfloat s, GLfloat t) {
  curTex[clientUnit][0] = s; curTex[clientUnit][1] = t;
  curTex[clientUnit][2] = 0.0f; curTex[clientUnit][3] = 1.0f;
}
void glTexCoord2i(GLint s, GLint t) { glTexCoord2f((float)s, (float)t); }
void glTexCoord2d(GLdouble s, GLdouble t) { glTexCoord2f((float)s, (float)t); }
void glTexCoord3f(GLfloat s, GLfloat t, GLfloat r) {
  curTex[clientUnit][0] = s; curTex[clientUnit][1] = t;
  curTex[clientUnit][2] = r; curTex[clientUnit][3] = 1.0f;
}
void glMultiTexCoord2fARB(GLenum target, GLfloat s, GLfloat t) {
  int u = (int)(target - GL_TEXTURE0_ARB);
  if (u < 0) u = 0; if (u > 1) u = 1;
  curTex[u][0] = s; curTex[u][1] = t; curTex[u][2] = 0.0f; curTex[u][3] = 1.0f;
}
void glMultiTexCoord3fARB(GLenum target, GLfloat s, GLfloat t, GLfloat r) {
  int u = (int)(target - GL_TEXTURE0_ARB);
  if (u < 0) u = 0; if (u > 1) u = 1;
  curTex[u][0] = s; curTex[u][1] = t; curTex[u][2] = r; curTex[u][3] = 1.0f;
}
void glMultiTexCoord2f(GLenum target, GLfloat s, GLfloat t) { glMultiTexCoord2fARB(target, s, t); }
void glMultiTexCoord3f(GLenum target, GLfloat s, GLfloat t, GLfloat r) { glMultiTexCoord3fARB(target, s, t, r); }
void glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) { (void)nx; (void)ny; (void)nz; ensure_init(); }

/* ------------------------------------------------------------------ */
/* vertex arrays                                                       */
/* ------------------------------------------------------------------ */

void glEnableClientState(GLenum array) {
  ensure_init();
  switch (array) {
    case GL_VERTEX_ARRAY: vtxArr.enabled = true; break;
    case GL_COLOR_ARRAY: colArr.enabled = true; break;
    case GL_NORMAL_ARRAY: nrmArr.enabled = true; break;
    case GL_TEXTURE_COORD_ARRAY: texArr[clientUnit].enabled = true; break;
    default: break;
  }
}
void glDisableClientState(GLenum array) {
  ensure_init();
  switch (array) {
    case GL_VERTEX_ARRAY: vtxArr.enabled = false; break;
    case GL_COLOR_ARRAY: colArr.enabled = false; break;
    case GL_NORMAL_ARRAY: nrmArr.enabled = false; break;
    case GL_TEXTURE_COORD_ARRAY: texArr[clientUnit].enabled = false; break;
    default: break;
  }
}
void glVertexPointer(GLint size, GLenum type, GLsizei stride, const void *pointer) {
  ensure_init();
  vtxArr.size = size; vtxArr.type = type; vtxArr.stride = stride; vtxArr.ptr = pointer;
}
void glColorPointer(GLint size, GLenum type, GLsizei stride, const void *pointer) {
  ensure_init();
  colArr.size = size; colArr.type = type; colArr.stride = stride; colArr.ptr = pointer;
}
void glNormalPointer(GLenum type, GLsizei stride, const void *pointer) {
  ensure_init();
  nrmArr.type = type; nrmArr.stride = stride; nrmArr.ptr = pointer;
}
void glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void *pointer) {
  ensure_init();
  ArrState &a = texArr[clientUnit];
  a.size = size; a.type = type; a.stride = stride; a.ptr = pointer;
}

void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
  ensure_init();
  if (count <= 0) return;
  if ((mode == GL_QUADS || mode == GL_LINE_LOOP || mode == GL_QUAD_STRIP || mode == GL_POLYGON) ||
      fillMode_ == GL_LINE) {
    // convert path (needs CPU copy)
    tmpFetch.resize(count);
    for (GLsizei i = 0; i < count; i++) fetch_vertex(first + i, &tmpFetch[i]);
    draw_cpu_verts(&tmpFetch[0], count, mode);
    return;
  }
  // direct path: fetch whole range into VBO
  tmpFetch.resize(count);
  for (GLsizei i = 0; i < count; i++) fetch_vertex(first + i, &tmpFetch[i]);
  if (recActive) {
    DLItem &dl = dlists[recListId];
    DLBatch b; b.mode = mode; b.verts = tmpFetch;
    dl.batches.push_back(std::move(b));
    return;
  }
  upload_and_draw_range(&tmpFetch[0], (size_t)count, mode, 0, count);
}

static void draw_elements_impl(GLenum mode, GLsizei count, GLenum type, const void *indices) {
  if (count <= 0 || !indices) return;
  GLenum gmode;
  tmpFetch.resize(count);
  const unsigned char *ib = (const unsigned char *)indices;
  for (GLsizei i = 0; i < count; i++) {
    unsigned int idx = read_index(ib, (size_t)i, type);
    fetch_vertex((int)idx, &tmpFetch[i]);
  }
  convert_primitive(&tmpFetch[0], count, mode, tmpConvert, &gmode);
  if (!tmpConvert.empty()) draw_converted(gmode, &tmpConvert[0], (int)tmpConvert.size());
}

void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices) {
  ensure_init();
  draw_elements_impl(mode, count, type, indices);
}
void glDrawRangeElementsEXT(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void *indices) {
  (void)start; (void)end;
  ensure_init();
  draw_elements_impl(mode, count, type, indices);
}
void glDrawRangeElements(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void *indices) {
  glDrawRangeElementsEXT(mode, start, end, count, type, indices);
}

void glMultiDrawArraysEXT(GLenum mode, const GLint *first, const GLsizei *count, GLsizei primcount) {
  ensure_init();
  if (primcount <= 0) return;
  if (mode == GL_QUADS || mode == GL_LINE_LOOP || mode == GL_QUAD_STRIP || mode == GL_POLYGON ||
      fillMode_ == GL_LINE) {
    for (GLsizei i = 0; i < primcount; i++) glDrawArrays(mode, first[i], count[i]);
    return;
  }
  if (recActive) {
    for (GLsizei i = 0; i < primcount; i++) glDrawArrays(mode, first[i], count[i]);
    return;
  }
  int lo = first[0], hi = first[0] + count[0];
  for (GLsizei i = 1; i < primcount; i++) {
    if (count[i] <= 0) continue;
    if (first[i] < lo) lo = first[i];
    if (first[i] + count[i] > hi) hi = first[i] + count[i];
  }
  if (hi <= lo) return;
  int total = hi - lo;
  tmpFetch.resize(total);
  for (int i = 0; i < total; i++) fetch_vertex(lo + i, &tmpFetch[i]);

  // upload once, draw every range
  gles.BindBuffer(G3_ARRAY_BUFFER, vboVerts);
  size_t bytes = (size_t)total * sizeof(Vtx);
  gles.BufferData(G3_ARRAY_BUFFER, (GLsizeiptr_)bytes, &tmpFetch[0], G3_STREAM_DRAW);
  if (bytes > vboCap) vboCap = bytes;
  apply_state();
  set_uniforms();
  setup_attribs(0);
  for (GLsizei i = 0; i < primcount; i++) {
    if (count[i] <= 0) continue;
    gles.DrawArrays(mode, first[i] - lo, count[i]);
  }
}
void glMultiDrawArrays(GLenum mode, const GLint *first, const GLsizei *count, GLsizei primcount) {
  glMultiDrawArraysEXT(mode, first, count, primcount);
}

void glMultiDrawElementsEXT(GLenum mode, const GLsizei *count, GLenum type, const void *const *indices, GLsizei primcount) {
  ensure_init();
  for (GLsizei i = 0; i < primcount; i++) {
    if (count[i] <= 0) continue;
    draw_elements_impl(mode, count[i], type, indices[i]);
  }
}
void glMultiDrawElements(GLenum mode, const GLsizei *count, GLenum type, const void *const *indices, GLsizei primcount) {
  glMultiDrawElementsEXT(mode, count, type, indices, primcount);
}

/* ------------------------------------------------------------------ */
/* readback                                                            */
/* ------------------------------------------------------------------ */

void glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels) {
  ensure_init();
  if (width <= 0 || height <= 0) return;
  if (format == GL_DEPTH_COMPONENT) {
    GLint prevPack = 4;
    gles.GetIntegerv(GL_PACK_ALIGNMENT, &prevPack);
    gles.PixelStorei(GL_PACK_ALIGNMENT, 1);
    gles.ReadPixels(x, y, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, pixels);
    gles.PixelStorei(GL_PACK_ALIGNMENT, prevPack);
    if (gles.GetError() != G3_NO_ERROR) {
      float *dst = (float *)pixels;
      for (int i = 0; i < width * height; i++) dst[i] = 1.0f;
    }
    return;
  }
  if (format == GL_RGBA && type == GL_UNSIGNED_BYTE) {
    GLint prevPack = 4;
    gles.GetIntegerv(GL_PACK_ALIGNMENT, &prevPack);
    gles.PixelStorei(GL_PACK_ALIGNMENT, 1);
    gles.ReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    gles.PixelStorei(GL_PACK_ALIGNMENT, prevPack);
    return;
  }
  // read RGBA and convert
  std::vector<unsigned char> rgba((size_t)width * height * 4);
  GLint prevPack = 0;
  gles.GetIntegerv(GL_PACK_ALIGNMENT, &prevPack);
  gles.PixelStorei(GL_PACK_ALIGNMENT, 1);
  gles.ReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, &rgba[0]);
  gles.PixelStorei(GL_PACK_ALIGNMENT, prevPack);
  size_t n = (size_t)width * height;
  if (format == GL_RGB && type == GL_UNSIGNED_BYTE) {
    unsigned char *dst = (unsigned char *)pixels;
    for (size_t i = 0; i < n; i++) {
      dst[i * 3 + 0] = rgba[i * 4 + 0];
      dst[i * 3 + 1] = rgba[i * 4 + 1];
      dst[i * 3 + 2] = rgba[i * 4 + 2];
    }
  } else if ((format == GL_RED || format == GL_ALPHA) && type == GL_FLOAT) {
    float *dst = (float *)pixels;
    int ch = (format == GL_RED) ? 0 : 3;
    for (size_t i = 0; i < n; i++) dst[i] = rgba[i * 4 + ch] / 255.0f;
  } else if ((format == GL_RED || format == GL_ALPHA) && type == GL_UNSIGNED_BYTE) {
    unsigned char *dst = (unsigned char *)pixels;
    int ch = (format == GL_RED) ? 0 : 3;
    for (size_t i = 0; i < n; i++) dst[i] = rgba[i * 4 + ch];
  } else if (format == GL_RGBA) {
    memcpy(pixels, &rgba[0], n * 4);
  }
}

/* ------------------------------------------------------------------ */
/* display lists                                                       */
/* ------------------------------------------------------------------ */

GLuint glGenLists(GLsizei range) {
  ensure_init();
  if (range <= 0) return 0;
  GLuint base = nextListId;
  nextListId += range;
  return base;
}
void glNewList(GLuint list, GLenum mode) {
  ensure_init();
  (void)mode;
  recActive = true;
  recListId = list;
  dlists[list].batches.clear();
}
void glEndList(void) {
  ensure_init();
  recActive = false;
}
void glCallList(GLuint list) {
  ensure_init();
  std::unordered_map<GLuint, DLItem>::iterator it = dlists.find(list);
  if (it == dlists.end()) return;
  for (size_t i = 0; i < it->second.batches.size(); i++) {
    DLBatch &b = it->second.batches[i];
    if (recActive) {
      DLItem &dl = dlists[recListId];
      dl.batches.push_back(DLBatch{b.mode, b.verts});
    } else {
      draw_converted(b.mode, &b.verts[0], (int)b.verts.size());
    }
  }
}
void glDeleteLists(GLuint list, GLsizei range) {
  ensure_init();
  for (GLsizei i = 0; i < range; i++) dlists.erase(list + i);
}

/* ------------------------------------------------------------------ */
/* extension lookup                                                    */
/* ------------------------------------------------------------------ */

extern "C" void *ac_gl_getprocaddress(const char *name) {
  ensure_init();
  struct Entry { const char *n; void *p; };
  static const Entry table[] = {
    {"glActiveTextureARB", (void *)&glActiveTextureARB},
    {"glClientActiveTextureARB", (void *)&glClientActiveTextureARB},
    {"glMultiTexCoord2fARB", (void *)&glMultiTexCoord2fARB},
    {"glMultiTexCoord3fARB", (void *)&glMultiTexCoord3fARB},
    {"glMultiDrawArraysEXT", (void *)&glMultiDrawArraysEXT},
    {"glMultiDrawElementsEXT", (void *)&glMultiDrawElementsEXT},
    {"glDrawRangeElementsEXT", (void *)&glDrawRangeElementsEXT},
    {"glActiveStencilFaceEXT", (void *)&glActiveStencilFaceEXT},
    {"glStencilOpSeparateATI", (void *)&glStencilOpSeparateATI},
    {"glStencilFuncSeparateATI", (void *)&glStencilFuncSeparateATI},
  };
  for (size_t i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
    if (strcmp(table[i].n, name) == 0) return table[i].p;
  }
  return NULL;
}
