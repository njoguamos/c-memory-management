add_executable(structs_demo_test main.c)
target_link_libraries(structs_demo_test PRIVATE munit)
add_test(NAME structs_demo_test COMMAND structs_demo_test)
