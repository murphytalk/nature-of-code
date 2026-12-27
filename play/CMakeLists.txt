set(target play)

add_src_libs_ (src the_SRC)
add_executable(play ${the_SRC})
target_include_directories(play PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
target_include_directories(play SYSTEM PRIVATE
    ${cli11_SOURCE_DIR}/include
    ${raylib-cpp_SOURCE_DIR}/include
)
target_link_libraries(play PRIVATE raylib)

