file(GLOB_RECURSE sources "*.cpp" "*.h")
add_library(goto-programs ${sources})

generic_includes(goto-programs)

target_link_libraries(goto-programs util assembler langapi analyses linking ansi-c)

add_executable(write_goto_example write_goto_example.cpp)
target_link_libraries(write_goto_example goto-programs util json-symtab-language)
