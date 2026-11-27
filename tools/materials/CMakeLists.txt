add_executable(nioro-materials main.cpp)
target_link_libraries(nioro-materials PRIVATE nioro_engine)

add_executable(nioro-apk ${CMAKE_CURRENT_SOURCE_DIR}/../apk/main.cpp)
target_link_libraries(nioro-apk PRIVATE nioro_engine)
