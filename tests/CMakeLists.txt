add_executable(nioro-tests test_main.cpp)
target_link_libraries(nioro-tests PRIVATE nioro_engine)
add_test(NAME nioro-tests COMMAND nioro-tests)
