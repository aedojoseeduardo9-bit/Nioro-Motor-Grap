# Biblioteca principal del motor.
add_library(nioro_engine STATIC
  src/Engine.cpp
  src/core/Log.cpp
  src/core/FileSystem.cpp
  src/material/MaterialLibrary.cpp
  src/render/Mesh.cpp
  src/render/Shader.cpp
  src/render/Renderer.cpp
  src/render/Image.cpp
  src/render/Overlay.cpp
  src/render/Font.cpp
  src/render/PngDecoder.cpp
  src/render/Texture.cpp
  src/render/Particles.cpp
  src/core/Inflate.cpp
  src/audio/Audio.cpp
  src/audio/AudioBackend.cpp
  src/physics/Physics.cpp
  src/scene/Scene.cpp
  src/script/ScriptEngine.cpp
)
target_include_directories(nioro_engine PUBLIC include)
target_link_libraries(nioro_engine PUBLIC qjs)

find_package(Threads REQUIRED)
target_link_libraries(nioro_engine PUBLIC Threads::Threads)

if(ANDROID)
  target_link_libraries(nioro_engine PUBLIC GLESv3 OpenSLES log)
else()
  find_path(NIORO_GLES3_INCLUDE GLES3/gl3.h)
  find_library(NIORO_GLESV2_LIB NAMES GLESv2 libGLESv2)
  if(NOT NIORO_GLES3_INCLUDE OR NOT NIORO_GLESV2_LIB)
    message(FATAL_ERROR "Falta OpenGL ES 3 (en Ubuntu: sudo apt install libgles-dev libegl-dev)")
  endif()
  target_include_directories(nioro_engine PUBLIC ${NIORO_GLES3_INCLUDE})
  target_link_libraries(nioro_engine PUBLIC ${NIORO_GLESV2_LIB})
  # Sonido en Linux: ALSA (si no esta, el motor funciona sin sonido).
  find_path(NIORO_ALSA_INCLUDE alsa/asoundlib.h)
  find_library(NIORO_ALSA_LIB asound)
  if(NIORO_ALSA_INCLUDE AND NIORO_ALSA_LIB)
    target_compile_definitions(nioro_engine PRIVATE NIORO_HAS_ALSA=1)
    target_link_libraries(nioro_engine PUBLIC ${NIORO_ALSA_LIB})
  else()
    message(STATUS "ALSA no encontrado: sin sonido en Linux (sudo apt install libasound2-dev)")
  endif()
endif()

if(MSVC)
  target_compile_options(nioro_engine PRIVATE /W4)
else()
  target_compile_options(nioro_engine PRIVATE -Wall -Wextra)
endif()
