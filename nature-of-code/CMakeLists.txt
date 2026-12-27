set(target nc)

add_src_libs_ (src the_SRC)
add_executable(nc ${the_SRC})
target_include_directories(nc PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
target_include_directories(nc SYSTEM PRIVATE
    ${cli11_SOURCE_DIR}/include
    ${raylib-cpp_SOURCE_DIR}/include
)
target_link_libraries(nc PRIVATE raylib)

