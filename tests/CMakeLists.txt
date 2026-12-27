add_executable(noise_test noise_test.cxx)
target_include_directories(noise_test PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(noise_test PRIVATE doctest::doctest)

add_test(NAME noise_test COMMAND noise_test)
