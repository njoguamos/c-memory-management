add_executable(structs_intro main.c)
target_link_libraries(structs_intro PRIVATE munit)
add_test(NAME structs_intro COMMAND structs_intro)
