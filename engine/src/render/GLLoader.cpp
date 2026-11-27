// GENERADO por tools/gen_gl.py - no editar a mano.
#include "nioro/render/GL.h"

#if !defined(__ANDROID__)

#include "nioro/core/Log.h"

extern "C" {
PFN_glActiveTexture nioro_glActiveTexture = nullptr;
PFN_glAttachShader nioro_glAttachShader = nullptr;
PFN_glBindAttribLocation nioro_glBindAttribLocation = nullptr;
PFN_glBindBuffer nioro_glBindBuffer = nullptr;
PFN_glBindTexture nioro_glBindTexture = nullptr;
PFN_glBindVertexArray nioro_glBindVertexArray = nullptr;
PFN_glBlendFunc nioro_glBlendFunc = nullptr;
PFN_glBlendFuncSeparate nioro_glBlendFuncSeparate = nullptr;
PFN_glBufferData nioro_glBufferData = nullptr;
PFN_glClear nioro_glClear = nullptr;
PFN_glClearColor nioro_glClearColor = nullptr;
PFN_glCompileShader nioro_glCompileShader = nullptr;
PFN_glCreateProgram nioro_glCreateProgram = nullptr;
PFN_glCreateShader nioro_glCreateShader = nullptr;
PFN_glCullFace nioro_glCullFace = nullptr;
PFN_glDeleteBuffers nioro_glDeleteBuffers = nullptr;
PFN_glDeleteProgram nioro_glDeleteProgram = nullptr;
PFN_glDeleteShader nioro_glDeleteShader = nullptr;
PFN_glDeleteTextures nioro_glDeleteTextures = nullptr;
PFN_glDeleteVertexArrays nioro_glDeleteVertexArrays = nullptr;
PFN_glDepthFunc nioro_glDepthFunc = nullptr;
PFN_glDepthMask nioro_glDepthMask = nullptr;
PFN_glDisable nioro_glDisable = nullptr;
PFN_glDrawArrays nioro_glDrawArrays = nullptr;
PFN_glDrawElements nioro_glDrawElements = nullptr;
PFN_glEnable nioro_glEnable = nullptr;
PFN_glEnableVertexAttribArray nioro_glEnableVertexAttribArray = nullptr;
PFN_glGenBuffers nioro_glGenBuffers = nullptr;
PFN_glGenTextures nioro_glGenTextures = nullptr;
PFN_glGenVertexArrays nioro_glGenVertexArrays = nullptr;
PFN_glGenerateMipmap nioro_glGenerateMipmap = nullptr;
PFN_glGetProgramInfoLog nioro_glGetProgramInfoLog = nullptr;
PFN_glGetProgramiv nioro_glGetProgramiv = nullptr;
PFN_glGetShaderInfoLog nioro_glGetShaderInfoLog = nullptr;
PFN_glGetShaderiv nioro_glGetShaderiv = nullptr;
PFN_glGetString nioro_glGetString = nullptr;
PFN_glGetUniformLocation nioro_glGetUniformLocation = nullptr;
PFN_glLinkProgram nioro_glLinkProgram = nullptr;
PFN_glPixelStorei nioro_glPixelStorei = nullptr;
PFN_glReadPixels nioro_glReadPixels = nullptr;
PFN_glShaderSource nioro_glShaderSource = nullptr;
PFN_glTexImage2D nioro_glTexImage2D = nullptr;
PFN_glTexParameteri nioro_glTexParameteri = nullptr;
PFN_glUniform1f nioro_glUniform1f = nullptr;
PFN_glUniform1i nioro_glUniform1i = nullptr;
PFN_glUniform2f nioro_glUniform2f = nullptr;
PFN_glUniform3f nioro_glUniform3f = nullptr;
PFN_glUniform4f nioro_glUniform4f = nullptr;
PFN_glUniformMatrix3fv nioro_glUniformMatrix3fv = nullptr;
PFN_glUniformMatrix4fv nioro_glUniformMatrix4fv = nullptr;
PFN_glUseProgram nioro_glUseProgram = nullptr;
PFN_glVertexAttribPointer nioro_glVertexAttribPointer = nullptr;
PFN_glViewport nioro_glViewport = nullptr;
}

namespace nioro {

bool loadGL(void* (*getProc)(const char* name)) {
    bool ok = true;
    nioro_glActiveTexture = reinterpret_cast<PFN_glActiveTexture>(getProc("glActiveTexture"));
    if (!nioro_glActiveTexture) { NIORO_ERROR("OpenGL: falta glActiveTexture"); ok = false; }
    nioro_glAttachShader = reinterpret_cast<PFN_glAttachShader>(getProc("glAttachShader"));
    if (!nioro_glAttachShader) { NIORO_ERROR("OpenGL: falta glAttachShader"); ok = false; }
    nioro_glBindAttribLocation = reinterpret_cast<PFN_glBindAttribLocation>(getProc("glBindAttribLocation"));
    if (!nioro_glBindAttribLocation) { NIORO_ERROR("OpenGL: falta glBindAttribLocation"); ok = false; }
    nioro_glBindBuffer = reinterpret_cast<PFN_glBindBuffer>(getProc("glBindBuffer"));
    if (!nioro_glBindBuffer) { NIORO_ERROR("OpenGL: falta glBindBuffer"); ok = false; }
    nioro_glBindTexture = reinterpret_cast<PFN_glBindTexture>(getProc("glBindTexture"));
    if (!nioro_glBindTexture) { NIORO_ERROR("OpenGL: falta glBindTexture"); ok = false; }
    nioro_glBindVertexArray = reinterpret_cast<PFN_glBindVertexArray>(getProc("glBindVertexArray"));
    if (!nioro_glBindVertexArray) { NIORO_ERROR("OpenGL: falta glBindVertexArray"); ok = false; }
    nioro_glBlendFunc = reinterpret_cast<PFN_glBlendFunc>(getProc("glBlendFunc"));
    if (!nioro_glBlendFunc) { NIORO_ERROR("OpenGL: falta glBlendFunc"); ok = false; }
    nioro_glBlendFuncSeparate = reinterpret_cast<PFN_glBlendFuncSeparate>(getProc("glBlendFuncSeparate"));
    if (!nioro_glBlendFuncSeparate) { NIORO_ERROR("OpenGL: falta glBlendFuncSeparate"); ok = false; }
    nioro_glBufferData = reinterpret_cast<PFN_glBufferData>(getProc("glBufferData"));
    if (!nioro_glBufferData) { NIORO_ERROR("OpenGL: falta glBufferData"); ok = false; }
    nioro_glClear = reinterpret_cast<PFN_glClear>(getProc("glClear"));
    if (!nioro_glClear) { NIORO_ERROR("OpenGL: falta glClear"); ok = false; }
    nioro_glClearColor = reinterpret_cast<PFN_glClearColor>(getProc("glClearColor"));
    if (!nioro_glClearColor) { NIORO_ERROR("OpenGL: falta glClearColor"); ok = false; }
    nioro_glCompileShader = reinterpret_cast<PFN_glCompileShader>(getProc("glCompileShader"));
    if (!nioro_glCompileShader) { NIORO_ERROR("OpenGL: falta glCompileShader"); ok = false; }
    nioro_glCreateProgram = reinterpret_cast<PFN_glCreateProgram>(getProc("glCreateProgram"));
    if (!nioro_glCreateProgram) { NIORO_ERROR("OpenGL: falta glCreateProgram"); ok = false; }
    nioro_glCreateShader = reinterpret_cast<PFN_glCreateShader>(getProc("glCreateShader"));
    if (!nioro_glCreateShader) { NIORO_ERROR("OpenGL: falta glCreateShader"); ok = false; }
    nioro_glCullFace = reinterpret_cast<PFN_glCullFace>(getProc("glCullFace"));
    if (!nioro_glCullFace) { NIORO_ERROR("OpenGL: falta glCullFace"); ok = false; }
    nioro_glDeleteBuffers = reinterpret_cast<PFN_glDeleteBuffers>(getProc("glDeleteBuffers"));
    if (!nioro_glDeleteBuffers) { NIORO_ERROR("OpenGL: falta glDeleteBuffers"); ok = false; }
    nioro_glDeleteProgram = reinterpret_cast<PFN_glDeleteProgram>(getProc("glDeleteProgram"));
    if (!nioro_glDeleteProgram) { NIORO_ERROR("OpenGL: falta glDeleteProgram"); ok = false; }
    nioro_glDeleteShader = reinterpret_cast<PFN_glDeleteShader>(getProc("glDeleteShader"));
    if (!nioro_glDeleteShader) { NIORO_ERROR("OpenGL: falta glDeleteShader"); ok = false; }
    nioro_glDeleteTextures = reinterpret_cast<PFN_glDeleteTextures>(getProc("glDeleteTextures"));
    if (!nioro_glDeleteTextures) { NIORO_ERROR("OpenGL: falta glDeleteTextures"); ok = false; }
    nioro_glDeleteVertexArrays = reinterpret_cast<PFN_glDeleteVertexArrays>(getProc("glDeleteVertexArrays"));
    if (!nioro_glDeleteVertexArrays) { NIORO_ERROR("OpenGL: falta glDeleteVertexArrays"); ok = false; }
    nioro_glDepthFunc = reinterpret_cast<PFN_glDepthFunc>(getProc("glDepthFunc"));
    if (!nioro_glDepthFunc) { NIORO_ERROR("OpenGL: falta glDepthFunc"); ok = false; }
    nioro_glDepthMask = reinterpret_cast<PFN_glDepthMask>(getProc("glDepthMask"));
    if (!nioro_glDepthMask) { NIORO_ERROR("OpenGL: falta glDepthMask"); ok = false; }
    nioro_glDisable = reinterpret_cast<PFN_glDisable>(getProc("glDisable"));
    if (!nioro_glDisable) { NIORO_ERROR("OpenGL: falta glDisable"); ok = false; }
    nioro_glDrawArrays = reinterpret_cast<PFN_glDrawArrays>(getProc("glDrawArrays"));
    if (!nioro_glDrawArrays) { NIORO_ERROR("OpenGL: falta glDrawArrays"); ok = false; }
    nioro_glDrawElements = reinterpret_cast<PFN_glDrawElements>(getProc("glDrawElements"));
    if (!nioro_glDrawElements) { NIORO_ERROR("OpenGL: falta glDrawElements"); ok = false; }
    nioro_glEnable = reinterpret_cast<PFN_glEnable>(getProc("glEnable"));
    if (!nioro_glEnable) { NIORO_ERROR("OpenGL: falta glEnable"); ok = false; }
    nioro_glEnableVertexAttribArray = reinterpret_cast<PFN_glEnableVertexAttribArray>(getProc("glEnableVertexAttribArray"));
    if (!nioro_glEnableVertexAttribArray) { NIORO_ERROR("OpenGL: falta glEnableVertexAttribArray"); ok = false; }
    nioro_glGenBuffers = reinterpret_cast<PFN_glGenBuffers>(getProc("glGenBuffers"));
    if (!nioro_glGenBuffers) { NIORO_ERROR("OpenGL: falta glGenBuffers"); ok = false; }
    nioro_glGenTextures = reinterpret_cast<PFN_glGenTextures>(getProc("glGenTextures"));
    if (!nioro_glGenTextures) { NIORO_ERROR("OpenGL: falta glGenTextures"); ok = false; }
    nioro_glGenVertexArrays = reinterpret_cast<PFN_glGenVertexArrays>(getProc("glGenVertexArrays"));
    if (!nioro_glGenVertexArrays) { NIORO_ERROR("OpenGL: falta glGenVertexArrays"); ok = false; }
    nioro_glGenerateMipmap = reinterpret_cast<PFN_glGenerateMipmap>(getProc("glGenerateMipmap"));
    if (!nioro_glGenerateMipmap) { NIORO_ERROR("OpenGL: falta glGenerateMipmap"); ok = false; }
    nioro_glGetProgramInfoLog = reinterpret_cast<PFN_glGetProgramInfoLog>(getProc("glGetProgramInfoLog"));
    if (!nioro_glGetProgramInfoLog) { NIORO_ERROR("OpenGL: falta glGetProgramInfoLog"); ok = false; }
    nioro_glGetProgramiv = reinterpret_cast<PFN_glGetProgramiv>(getProc("glGetProgramiv"));
    if (!nioro_glGetProgramiv) { NIORO_ERROR("OpenGL: falta glGetProgramiv"); ok = false; }
    nioro_glGetShaderInfoLog = reinterpret_cast<PFN_glGetShaderInfoLog>(getProc("glGetShaderInfoLog"));
    if (!nioro_glGetShaderInfoLog) { NIORO_ERROR("OpenGL: falta glGetShaderInfoLog"); ok = false; }
    nioro_glGetShaderiv = reinterpret_cast<PFN_glGetShaderiv>(getProc("glGetShaderiv"));
    if (!nioro_glGetShaderiv) { NIORO_ERROR("OpenGL: falta glGetShaderiv"); ok = false; }
    nioro_glGetString = reinterpret_cast<PFN_glGetString>(getProc("glGetString"));
    if (!nioro_glGetString) { NIORO_ERROR("OpenGL: falta glGetString"); ok = false; }
    nioro_glGetUniformLocation = reinterpret_cast<PFN_glGetUniformLocation>(getProc("glGetUniformLocation"));
    if (!nioro_glGetUniformLocation) { NIORO_ERROR("OpenGL: falta glGetUniformLocation"); ok = false; }
    nioro_glLinkProgram = reinterpret_cast<PFN_glLinkProgram>(getProc("glLinkProgram"));
    if (!nioro_glLinkProgram) { NIORO_ERROR("OpenGL: falta glLinkProgram"); ok = false; }
    nioro_glPixelStorei = reinterpret_cast<PFN_glPixelStorei>(getProc("glPixelStorei"));
    if (!nioro_glPixelStorei) { NIORO_ERROR("OpenGL: falta glPixelStorei"); ok = false; }
    nioro_glReadPixels = reinterpret_cast<PFN_glReadPixels>(getProc("glReadPixels"));
    if (!nioro_glReadPixels) { NIORO_ERROR("OpenGL: falta glReadPixels"); ok = false; }
    nioro_glShaderSource = reinterpret_cast<PFN_glShaderSource>(getProc("glShaderSource"));
    if (!nioro_glShaderSource) { NIORO_ERROR("OpenGL: falta glShaderSource"); ok = false; }
    nioro_glTexImage2D = reinterpret_cast<PFN_glTexImage2D>(getProc("glTexImage2D"));
    if (!nioro_glTexImage2D) { NIORO_ERROR("OpenGL: falta glTexImage2D"); ok = false; }
    nioro_glTexParameteri = reinterpret_cast<PFN_glTexParameteri>(getProc("glTexParameteri"));
    if (!nioro_glTexParameteri) { NIORO_ERROR("OpenGL: falta glTexParameteri"); ok = false; }
    nioro_glUniform1f = reinterpret_cast<PFN_glUniform1f>(getProc("glUniform1f"));
    if (!nioro_glUniform1f) { NIORO_ERROR("OpenGL: falta glUniform1f"); ok = false; }
    nioro_glUniform1i = reinterpret_cast<PFN_glUniform1i>(getProc("glUniform1i"));
    if (!nioro_glUniform1i) { NIORO_ERROR("OpenGL: falta glUniform1i"); ok = false; }
    nioro_glUniform2f = reinterpret_cast<PFN_glUniform2f>(getProc("glUniform2f"));
    if (!nioro_glUniform2f) { NIORO_ERROR("OpenGL: falta glUniform2f"); ok = false; }
    nioro_glUniform3f = reinterpret_cast<PFN_glUniform3f>(getProc("glUniform3f"));
    if (!nioro_glUniform3f) { NIORO_ERROR("OpenGL: falta glUniform3f"); ok = false; }
    nioro_glUniform4f = reinterpret_cast<PFN_glUniform4f>(getProc("glUniform4f"));
    if (!nioro_glUniform4f) { NIORO_ERROR("OpenGL: falta glUniform4f"); ok = false; }
    nioro_glUniformMatrix3fv = reinterpret_cast<PFN_glUniformMatrix3fv>(getProc("glUniformMatrix3fv"));
    if (!nioro_glUniformMatrix3fv) { NIORO_ERROR("OpenGL: falta glUniformMatrix3fv"); ok = false; }
    nioro_glUniformMatrix4fv = reinterpret_cast<PFN_glUniformMatrix4fv>(getProc("glUniformMatrix4fv"));
    if (!nioro_glUniformMatrix4fv) { NIORO_ERROR("OpenGL: falta glUniformMatrix4fv"); ok = false; }
    nioro_glUseProgram = reinterpret_cast<PFN_glUseProgram>(getProc("glUseProgram"));
    if (!nioro_glUseProgram) { NIORO_ERROR("OpenGL: falta glUseProgram"); ok = false; }
    nioro_glVertexAttribPointer = reinterpret_cast<PFN_glVertexAttribPointer>(getProc("glVertexAttribPointer"));
    if (!nioro_glVertexAttribPointer) { NIORO_ERROR("OpenGL: falta glVertexAttribPointer"); ok = false; }
    nioro_glViewport = reinterpret_cast<PFN_glViewport>(getProc("glViewport"));
    if (!nioro_glViewport) { NIORO_ERROR("OpenGL: falta glViewport"); ok = false; }
    return ok;
}

}  // namespace nioro

#endif
