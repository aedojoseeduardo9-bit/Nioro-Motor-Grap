# Reproductor de escritorio: abre una ventana y ejecuta un juego (carpeta con main.js).
find_package(glfw3 3.3 QUIET)
if(NOT glfw3_FOUND)
  include(FetchContent)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(glfw)
endif()

add_executable(nioro-player main.cpp)
target_link_libraries(nioro-player PRIVATE nioro_engine glfw)

# En Windows: programa de ventana (sin consola negra detras).
option(NIORO_WINDOWS_GUI "nioro-player sin ventana de consola en Windows" ON)
if(MSVC AND NIORO_WINDOWS_GUI)
  target_link_options(nioro-player PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
endif()
