set(target menu)

add_src_libs_ (src the_SRC)

# menu only reads app metadata, so it links just one app_def.cxx per registered
# app, not the apps' entry points or visualization code.
set(app_defs
    ${CMAKE_SOURCE_DIR}/play/src/app_def.cxx
    ${CMAKE_SOURCE_DIR}/nature-of-code/src/app_def.cxx
)

add_executable(menu ${the_SRC} ${app_defs})
target_include_directories(menu PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)
target_include_directories(menu SYSTEM PRIVATE
    ${cli11_SOURCE_DIR}/include
    ${raylib-cpp_SOURCE_DIR}/include
    # raygui_SOURCE_DIR is the fetch root; the header lives in src/.
    # SYSTEM keeps raygui.h's warnings out of the menu build.
    ${raygui_SOURCE_DIR}/src
)
# raygui is header-only (INTERFACE target) and its interface include dir is
# not SYSTEM, which would flood the menu build with raygui.h warnings; the
# SYSTEM include path above replaces it.
target_link_libraries(menu PRIVATE raylib)
