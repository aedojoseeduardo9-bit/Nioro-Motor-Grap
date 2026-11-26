# Libreria nativa del reproductor Android.
cmake_minimum_required(VERSION 3.22)
project(nioro_android LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

get_filename_component(NIORO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../.." ABSOLUTE)

include(${NIORO_ROOT}/cmake/Dependencies.cmake)
add_subdirectory(${NIORO_ROOT}/engine ${CMAKE_CURRENT_BINARY_DIR}/nioro_engine)

add_library(native_app_glue STATIC
  ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)
target_include_directories(native_app_glue PUBLIC
  ${ANDROID_NDK}/sources/android/native_app_glue)

add_library(nioro_player SHARED android_main.cpp)
target_link_options(nioro_player PRIVATE "-uANativeActivity_onCreate")
target_link_libraries(nioro_player PRIVATE nioro_engine native_app_glue android EGL GLESv3 log)
