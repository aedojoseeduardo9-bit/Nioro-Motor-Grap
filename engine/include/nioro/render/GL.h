// Nioro Motor Grap - Cabecera unica de graficos.
// - Android: OpenGL ES 3.0 (del sistema).
// - PC (Windows, Mac, Linux): OpenGL 3.3 core con un cargador propio (GLDesktop.h).
// Los shaders se escriben una vez (GLSL ES 3.00) y el motor los adapta a cada plataforma.
#pragma once

#if defined(__ANDROID__)
#include <GLES3/gl3.h>
#else
#include "nioro/render/GLDesktop.h"
#endif

namespace nioro {
// Cabecera de version que deben llevar los shaders en esta plataforma.
#if defined(__ANDROID__)
constexpr const char* kGlslVersion = "#version 300 es";
#else
constexpr const char* kGlslVersion = "#version 330 core";
#endif
}  // namespace nioro
