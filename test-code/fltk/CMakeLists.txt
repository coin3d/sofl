add_subdirectory(simple)

add_executable(buttons_with_image buttons_with_image.cpp)
target_link_libraries(buttons_with_image SoFl)

add_executable(flflex flflex.cpp)
target_link_libraries(flflex ${SOFL_FLTK_LIBRARIES})
