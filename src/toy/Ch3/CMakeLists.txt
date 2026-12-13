# For a better template to copy, see examples/standalone
add_subdirectory(include)

set(LLVM_LINK_COMPONENTS
  Support
  )

set(LLVM_TARGET_DEFINITIONS mlir/ToyCombine.td)
mlir_tablegen(ToyCombine.inc -gen-rewriters
  EXTRA_INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/include"
  )
add_public_tablegen_target(ToyCh3CombineIncGen)

file(GLOB_RECURSE TOY_CH3_SRCS CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
  )

add_toy_reference_chapter(toyc-ch3
  ${TOY_CH3_SRCS}

  DEPENDS
  ToyCh3OpsIncGen
  ToyCh3CombineIncGen
  )

target_include_directories(toyc-ch3 PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_BINARY_DIR}/include"
  "${CMAKE_CURRENT_BINARY_DIR}"
  )

target_link_libraries(toyc-ch3
  PRIVATE
    MLIRAnalysis
    MLIRFunctionInterfaces
    MLIRIR
    MLIRParser
    MLIRPass
    MLIRSideEffectInterfaces
    MLIRTransforms)

