# For a better template to copy, see examples/standalone
add_subdirectory(include)

set(LLVM_LINK_COMPONENTS
  Support
  )

set(LLVM_TARGET_DEFINITIONS mlir/ToyCombine.td)
mlir_tablegen(ToyCombine.inc -gen-rewriters
  EXTRA_INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/include"
  )
add_public_tablegen_target(ToyCh5CombineIncGen)

file(GLOB_RECURSE TOY_CH5_SRCS CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
  )

add_toy_reference_chapter(toyc-ch5
  ${TOY_CH5_SRCS}

  DEPENDS
  ToyCh5ShapeInferenceInterfaceIncGen
  ToyCh5OpsIncGen
  ToyCh5CombineIncGen
  )

target_include_directories(toyc-ch5 PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_BINARY_DIR}/include"
  "${CMAKE_CURRENT_BINARY_DIR}"
  )

target_link_libraries(toyc-ch5
  PRIVATE
    MLIRAnalysis
    MLIRCallInterfaces
    MLIRCastInterfaces
    MLIRFunctionInterfaces
    MLIRIR
    MLIRParser
    MLIRPass
    MLIRRegisterAllDialects
    MLIRRegisterAllExtensions
    MLIRSideEffectInterfaces
    MLIRSupport
    MLIRTransforms
  )
