# Dependencias externas del motor.
# - QuickJS-ng: interprete de JavaScript embebido (nativo, sin navegador).
#   Para compilar sin internet: -DNIORO_QUICKJS_DIR=/ruta/a/quickjs
include(FetchContent)

set(NIORO_QUICKJS_DIR "" CACHE PATH "Ruta local a QuickJS-ng (opcional)")
set(NIORO_QUICKJS_TAG "v0.10.1" CACHE STRING "Version de QuickJS-ng")

if(NOT TARGET qjs)
  set(QJS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(QJS_BUILD_LIBC OFF CACHE BOOL "" FORCE)
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

  if(NIORO_QUICKJS_DIR)
    add_subdirectory(${NIORO_QUICKJS_DIR} ${CMAKE_BINARY_DIR}/_deps/quickjs-build EXCLUDE_FROM_ALL)
  else()
    if(POLICY CMP0169)
      cmake_policy(SET CMP0169 OLD)
    endif()
    FetchContent_Declare(quickjs
      GIT_REPOSITORY https://github.com/quickjs-ng/quickjs.git
      GIT_TAG ${NIORO_QUICKJS_TAG}
      GIT_SHALLOW TRUE)
    FetchContent_GetProperties(quickjs)
    if(NOT quickjs_POPULATED)
      FetchContent_Populate(quickjs)
      add_subdirectory(${quickjs_SOURCE_DIR} ${quickjs_BINARY_DIR} EXCLUDE_FROM_ALL)
    endif()
  endif()
endif()
