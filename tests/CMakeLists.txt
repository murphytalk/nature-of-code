add_executable(noise_test noise_test.cxx)
target_include_directories(noise_test PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(noise_test PRIVATE doctest::doctest)

# app_test exercises app.hxx without raylib: header paths only, nothing to
# link (the myraylib template is never instantiated).
add_executable(app_test app_test.cxx)
target_include_directories(app_test PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_include_directories(app_test SYSTEM PRIVATE
    ${cli11_SOURCE_DIR}/include
    ${raylib-cpp_SOURCE_DIR}/include
    ${raylib_SOURCE_DIR}/src
)
target_link_libraries(app_test PRIVATE doctest::doctest)

add_test(NAME noise_test COMMAND noise_test)
add_test(NAME app_test COMMAND app_test)
