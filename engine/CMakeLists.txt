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
  src/render/GLLoader.cpp
  src/render/Font.cpp
  src/render/PngDecoder.cpp
  src/render/Texture.cpp
  src/render/Particles.cpp
  src/core/Inflate.cpp
  src/core/Zip.cpp
  src/core/Http.cpp
  src/core/Crypto.cpp
  src/android/ApkBuilder.cpp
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
elseif(WIN32)
  # Sonido: WinMM (incluido en Windows).
  target_link_libraries(nioro_engine PUBLIC winmm winhttp)
elseif(APPLE)
  # Sonido: CoreAudio (AudioToolbox, incluido en macOS).
  target_link_libraries(nioro_engine PUBLIC "-framework AudioToolbox" "-framework CoreFoundation")
else()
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
  target_compile_options(nioro_engine PRIVATE /W3 /utf-8)
  target_compile_definitions(nioro_engine PUBLIC _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
  target_compile_options(nioro_engine PRIVATE -Wall -Wextra)
endif()
