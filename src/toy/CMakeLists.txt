add_custom_target(Toy)

macro(add_toy_chapter name)
  add_dependencies(Toy ${name})
  add_llvm_executable(${name} ${ARGN})
  llvm_update_compile_flags(${name})
  mlir_check_all_link_libraries(${name})
endmacro(add_toy_chapter name)

add_subdirectory(Ch1)
add_subdirectory(Ch2)
add_subdirectory(Ch3)