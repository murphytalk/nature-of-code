set(target menu)

add_src_libs_ (src the_SRC)

# menu lists the apps registered by play, so it needs play's sources without its main()
add_src_libs_ (${CMAKE_SOURCE_DIR}/play/src play_SRC)
list(REMOVE_ITEM play_SRC ${CMAKE_SOURCE_DIR}/play/src/main.cxx)

add_executable(menu ${the_SRC} ${play_SRC})
target_include_directories(menu PRIVATE ${CMAKE_SOURCE_DIR}/play/src)
target_link_libraries(menu PRIVATE raylib raygui)
