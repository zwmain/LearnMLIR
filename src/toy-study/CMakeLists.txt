add_custom_target(ToyStudy)

macro(add_toy_study_chapter name)
  add_dependencies(ToyStudy ${name})
  add_llvm_executable(${name} ${ARGN})
  llvm_update_compile_flags(${name})
  mlir_check_all_link_libraries(${name})
endmacro(add_toy_study_chapter name)

add_subdirectory(Ch1)
add_subdirectory(Ch2)

