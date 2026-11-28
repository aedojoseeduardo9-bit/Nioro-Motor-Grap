// GENERADO por tools/gen_gl.py - no editar a mano.
// OpenGL para PC: punteros a funciones cargados al arrancar (Windows, Mac, Linux).
#pragma once

#include <cstddef>
#include <cstdint>

#if defined(_WIN32)
#define NIORO_GLAPI __stdcall
#else
#define NIORO_GLAPI
#endif

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef void GLvoid;
typedef int GLint;
typedef int GLsizei;
typedef unsigned int GLuint;
typedef float GLfloat;
typedef char GLchar;
typedef unsigned char GLubyte;
typedef std::ptrdiff_t GLsizeiptr;
typedef std::ptrdiff_t GLintptr;

#define GL_ARRAY_BUFFER 0x8892
#define GL_BACK 0x0405
#define GL_BLEND 0x0BE2
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_COMPILE_STATUS 0x8B81
#define GL_CULL_FACE 0x0B44
#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_DEPTH_TEST 0x0B71
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_FALSE 0
#define GL_FLOAT 0x1406
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_LEQUAL 0x0203
#define GL_LINEAR 0x2601
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_LINK_STATUS 0x8B82
#define GL_NEAREST 0x2600
#define GL_ONE 1
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_PACK_ALIGNMENT 0x0D05
#define GL_RENDERER 0x1F01
#define GL_RGBA 0x1908
#define GL_RGBA32F 0x8814
#define GL_SRC_ALPHA 0x0302
#define GL_STATIC_DRAW 0x88E4
#define GL_STREAM_DRAW 0x88E0
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_TRIANGLES 0x0004
#define GL_TRUE 1
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_UNSIGNED_BYTE 0x1401
#define GL_UNSIGNED_INT 0x1405
#define GL_VERSION 0x1F02
#define GL_VERTEX_SHADER 0x8B31

namespace nioro {
// Carga todas las funciones con la funcion de la plataforma (p. ej. glfwGetProcAddress).
// Devuelve false si falta alguna.
bool loadGL(void* (*getProc)(const char* name));
}  // namespace nioro

extern "C" {
typedef void (NIORO_GLAPI *PFN_glActiveTexture)(GLenum texture);
extern PFN_glActiveTexture nioro_glActiveTexture;
typedef void (NIORO_GLAPI *PFN_glAttachShader)(GLuint program, GLuint shader);
extern PFN_glAttachShader nioro_glAttachShader;
typedef void (NIORO_GLAPI *PFN_glBindAttribLocation)(GLuint program, GLuint index, const GLchar *name);
extern PFN_glBindAttribLocation nioro_glBindAttribLocation;
typedef void (NIORO_GLAPI *PFN_glBindBuffer)(GLenum target, GLuint buffer);
extern PFN_glBindBuffer nioro_glBindBuffer;
typedef void (NIORO_GLAPI *PFN_glBindTexture)(GLenum target, GLuint texture);
extern PFN_glBindTexture nioro_glBindTexture;
typedef void (NIORO_GLAPI *PFN_glBindVertexArray)(GLuint array);
extern PFN_glBindVertexArray nioro_glBindVertexArray;
typedef void (NIORO_GLAPI *PFN_glBlendFunc)(GLenum sfactor, GLenum dfactor);
extern PFN_glBlendFunc nioro_glBlendFunc;
typedef void (NIORO_GLAPI *PFN_glBlendFuncSeparate)(GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha);
extern PFN_glBlendFuncSeparate nioro_glBlendFuncSeparate;
typedef void (NIORO_GLAPI *PFN_glBufferData)(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
extern PFN_glBufferData nioro_glBufferData;
typedef void (NIORO_GLAPI *PFN_glClear)(GLbitfield mask);
extern PFN_glClear nioro_glClear;
typedef void (NIORO_GLAPI *PFN_glClearColor)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
extern PFN_glClearColor nioro_glClearColor;
typedef void (NIORO_GLAPI *PFN_glCompileShader)(GLuint shader);
extern PFN_glCompileShader nioro_glCompileShader;
typedef GLuint (NIORO_GLAPI *PFN_glCreateProgram)(void);
extern PFN_glCreateProgram nioro_glCreateProgram;
typedef GLuint (NIORO_GLAPI *PFN_glCreateShader)(GLenum type);
extern PFN_glCreateShader nioro_glCreateShader;
typedef void (NIORO_GLAPI *PFN_glCullFace)(GLenum mode);
extern PFN_glCullFace nioro_glCullFace;
typedef void (NIORO_GLAPI *PFN_glDeleteBuffers)(GLsizei n, const GLuint *buffers);
extern PFN_glDeleteBuffers nioro_glDeleteBuffers;
typedef void (NIORO_GLAPI *PFN_glDeleteProgram)(GLuint program);
extern PFN_glDeleteProgram nioro_glDeleteProgram;
typedef void (NIORO_GLAPI *PFN_glDeleteShader)(GLuint shader);
extern PFN_glDeleteShader nioro_glDeleteShader;
typedef void (NIORO_GLAPI *PFN_glDeleteTextures)(GLsizei n, const GLuint *textures);
extern PFN_glDeleteTextures nioro_glDeleteTextures;
typedef void (NIORO_GLAPI *PFN_glDeleteVertexArrays)(GLsizei n, const GLuint *arrays);
extern PFN_glDeleteVertexArrays nioro_glDeleteVertexArrays;
typedef void (NIORO_GLAPI *PFN_glDepthFunc)(GLenum func);
extern PFN_glDepthFunc nioro_glDepthFunc;
typedef void (NIORO_GLAPI *PFN_glDepthMask)(GLboolean flag);
extern PFN_glDepthMask nioro_glDepthMask;
typedef void (NIORO_GLAPI *PFN_glDisable)(GLenum cap);
extern PFN_glDisable nioro_glDisable;
typedef void (NIORO_GLAPI *PFN_glDrawArrays)(GLenum mode, GLint first, GLsizei count);
extern PFN_glDrawArrays nioro_glDrawArrays;
typedef void (NIORO_GLAPI *PFN_glDrawElements)(GLenum mode, GLsizei count, GLenum type, const void *indices);
extern PFN_glDrawElements nioro_glDrawElements;
typedef void (NIORO_GLAPI *PFN_glEnable)(GLenum cap);
extern PFN_glEnable nioro_glEnable;
typedef void (NIORO_GLAPI *PFN_glEnableVertexAttribArray)(GLuint index);
extern PFN_glEnableVertexAttribArray nioro_glEnableVertexAttribArray;
typedef void (NIORO_GLAPI *PFN_glGenBuffers)(GLsizei n, GLuint *buffers);
extern PFN_glGenBuffers nioro_glGenBuffers;
typedef void (NIORO_GLAPI *PFN_glGenTextures)(GLsizei n, GLuint *textures);
extern PFN_glGenTextures nioro_glGenTextures;
typedef void (NIORO_GLAPI *PFN_glGenVertexArrays)(GLsizei n, GLuint *arrays);
extern PFN_glGenVertexArrays nioro_glGenVertexArrays;
typedef void (NIORO_GLAPI *PFN_glGenerateMipmap)(GLenum target);
extern PFN_glGenerateMipmap nioro_glGenerateMipmap;
typedef void (NIORO_GLAPI *PFN_glGetProgramInfoLog)(GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
extern PFN_glGetProgramInfoLog nioro_glGetProgramInfoLog;
typedef void (NIORO_GLAPI *PFN_glGetProgramiv)(GLuint program, GLenum pname, GLint *params);
extern PFN_glGetProgramiv nioro_glGetProgramiv;
typedef void (NIORO_GLAPI *PFN_glGetShaderInfoLog)(GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
extern PFN_glGetShaderInfoLog nioro_glGetShaderInfoLog;
typedef void (NIORO_GLAPI *PFN_glGetShaderiv)(GLuint shader, GLenum pname, GLint *params);
extern PFN_glGetShaderiv nioro_glGetShaderiv;
typedef const GLubyte * (NIORO_GLAPI *PFN_glGetString)(GLenum name);
extern PFN_glGetString nioro_glGetString;
typedef GLint (NIORO_GLAPI *PFN_glGetUniformLocation)(GLuint program, const GLchar *name);
extern PFN_glGetUniformLocation nioro_glGetUniformLocation;
typedef void (NIORO_GLAPI *PFN_glLinkProgram)(GLuint program);
extern PFN_glLinkProgram nioro_glLinkProgram;
typedef void (NIORO_GLAPI *PFN_glPixelStorei)(GLenum pname, GLint param);
extern PFN_glPixelStorei nioro_glPixelStorei;
typedef void (NIORO_GLAPI *PFN_glReadPixels)(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels);
extern PFN_glReadPixels nioro_glReadPixels;
typedef void (NIORO_GLAPI *PFN_glShaderSource)(GLuint shader, GLsizei count, const GLchar *const*string, const GLint *length);
extern PFN_glShaderSource nioro_glShaderSource;
typedef void (NIORO_GLAPI *PFN_glTexImage2D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels);
extern PFN_glTexImage2D nioro_glTexImage2D;
typedef void (NIORO_GLAPI *PFN_glTexParameteri)(GLenum target, GLenum pname, GLint param);
extern PFN_glTexParameteri nioro_glTexParameteri;
typedef void (NIORO_GLAPI *PFN_glUniform1f)(GLint location, GLfloat v0);
extern PFN_glUniform1f nioro_glUniform1f;
typedef void (NIORO_GLAPI *PFN_glUniform1i)(GLint location, GLint v0);
extern PFN_glUniform1i nioro_glUniform1i;
typedef void (NIORO_GLAPI *PFN_glUniform2f)(GLint location, GLfloat v0, GLfloat v1);
extern PFN_glUniform2f nioro_glUniform2f;
typedef void (NIORO_GLAPI *PFN_glUniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
extern PFN_glUniform3f nioro_glUniform3f;
typedef void (NIORO_GLAPI *PFN_glUniform4f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
extern PFN_glUniform4f nioro_glUniform4f;
typedef void (NIORO_GLAPI *PFN_glUniformMatrix3fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
extern PFN_glUniformMatrix3fv nioro_glUniformMatrix3fv;
typedef void (NIORO_GLAPI *PFN_glUniformMatrix4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
extern PFN_glUniformMatrix4fv nioro_glUniformMatrix4fv;
typedef void (NIORO_GLAPI *PFN_glUseProgram)(GLuint program);
extern PFN_glUseProgram nioro_glUseProgram;
typedef void (NIORO_GLAPI *PFN_glVertexAttribPointer)(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *pointer);
extern PFN_glVertexAttribPointer nioro_glVertexAttribPointer;
typedef void (NIORO_GLAPI *PFN_glViewport)(GLint x, GLint y, GLsizei width, GLsizei height);
extern PFN_glViewport nioro_glViewport;
}
#define glActiveTexture nioro_glActiveTexture
#define glAttachShader nioro_glAttachShader
#define glBindAttribLocation nioro_glBindAttribLocation
#define glBindBuffer nioro_glBindBuffer
#define glBindTexture nioro_glBindTexture
#define glBindVertexArray nioro_glBindVertexArray
#define glBlendFunc nioro_glBlendFunc
#define glBlendFuncSeparate nioro_glBlendFuncSeparate
#define glBufferData nioro_glBufferData
#define glClear nioro_glClear
#define glClearColor nioro_glClearColor
#define glCompileShader nioro_glCompileShader
#define glCreateProgram nioro_glCreateProgram
#define glCreateShader nioro_glCreateShader
#define glCullFace nioro_glCullFace
#define glDeleteBuffers nioro_glDeleteBuffers
#define glDeleteProgram nioro_glDeleteProgram
#define glDeleteShader nioro_glDeleteShader
#define glDeleteTextures nioro_glDeleteTextures
#define glDeleteVertexArrays nioro_glDeleteVertexArrays
#define glDepthFunc nioro_glDepthFunc
#define glDepthMask nioro_glDepthMask
#define glDisable nioro_glDisable
#define glDrawArrays nioro_glDrawArrays
#define glDrawElements nioro_glDrawElements
#define glEnable nioro_glEnable
#define glEnableVertexAttribArray nioro_glEnableVertexAttribArray
#define glGenBuffers nioro_glGenBuffers
#define glGenTextures nioro_glGenTextures
#define glGenVertexArrays nioro_glGenVertexArrays
#define glGenerateMipmap nioro_glGenerateMipmap
#define glGetProgramInfoLog nioro_glGetProgramInfoLog
#define glGetProgramiv nioro_glGetProgramiv
#define glGetShaderInfoLog nioro_glGetShaderInfoLog
#define glGetShaderiv nioro_glGetShaderiv
#define glGetString nioro_glGetString
#define glGetUniformLocation nioro_glGetUniformLocation
#define glLinkProgram nioro_glLinkProgram
#define glPixelStorei nioro_glPixelStorei
#define glReadPixels nioro_glReadPixels
#define glShaderSource nioro_glShaderSource
#define glTexImage2D nioro_glTexImage2D
#define glTexParameteri nioro_glTexParameteri
#define glUniform1f nioro_glUniform1f
#define glUniform1i nioro_glUniform1i
#define glUniform2f nioro_glUniform2f
#define glUniform3f nioro_glUniform3f
#define glUniform4f nioro_glUniform4f
#define glUniformMatrix3fv nioro_glUniformMatrix3fv
#define glUniformMatrix4fv nioro_glUniformMatrix4fv
#define glUseProgram nioro_glUseProgram
#define glVertexAttribPointer nioro_glVertexAttribPointer
#define glViewport nioro_glViewport
