# Nioro Motor Grap - motor grafico nativo (C++ + JavaScript + GPU).
cmake_minimum_required(VERSION 3.22)
project(NioroMotorGrap VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Windows: incluir el runtime de C++ dentro del .exe (no hace falta instalar nada mas).
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# macOS: compatible desde macOS 11 (Big Sur).
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(NIORO_BUILD_PLAYER "Compilar el reproductor de escritorio (nioro-player)" ON)
option(NIORO_BUILD_TOOLS "Compilar herramientas (nioro-materials)" ON)
option(NIORO_BUILD_TESTS "Compilar pruebas" ON)

include(cmake/Dependencies.cmake)

add_subdirectory(engine)

if(NOT ANDROID)
  if(NIORO_BUILD_PLAYER)
    add_subdirectory(runtime/desktop)
  endif()
  if(NIORO_BUILD_TOOLS)
    add_subdirectory(tools/materials)
  endif()
  if(NIORO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
  endif()
endif()
