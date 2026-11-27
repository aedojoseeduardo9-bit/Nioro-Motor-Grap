add_executable(nioro-tests test_main.cpp)
target_link_libraries(nioro-tests PRIVATE nioro_engine)
target_include_directories(nioro-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME nioro-tests COMMAND nioro-tests)
