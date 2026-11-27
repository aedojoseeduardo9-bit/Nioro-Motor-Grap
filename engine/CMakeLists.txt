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
  src/scene/Scene.cpp
  src/script/ScriptEngine.cpp
)
target_include_directories(nioro_engine PUBLIC include)
target_link_libraries(nioro_engine PUBLIC qjs)

if(ANDROID)
  target_link_libraries(nioro_engine PUBLIC GLESv3 log)
else()
  find_path(NIORO_GLES3_INCLUDE GLES3/gl3.h)
  find_library(NIORO_GLESV2_LIB NAMES GLESv2 libGLESv2)
  if(NOT NIORO_GLES3_INCLUDE OR NOT NIORO_GLESV2_LIB)
    message(FATAL_ERROR "Falta OpenGL ES 3 (en Ubuntu: sudo apt install libgles-dev libegl-dev)")
  endif()
  target_include_directories(nioro_engine PUBLIC ${NIORO_GLES3_INCLUDE})
  target_link_libraries(nioro_engine PUBLIC ${NIORO_GLESV2_LIB})
endif()

if(MSVC)
  target_compile_options(nioro_engine PRIVATE /W4)
else()
  target_compile_options(nioro_engine PRIVATE -Wall -Wextra)
endif()
