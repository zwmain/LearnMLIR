# Most dialects should use add_mlir_dialect().  See examples/standalone.
get_filename_component(TOY_CH6_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(LLVM_TARGET_DEFINITIONS Ops.td)
mlir_tablegen(Ops.h.inc -gen-op-decls EXTRA_INCLUDES "${TOY_CH6_INCLUDE_DIR}")
mlir_tablegen(Ops.cpp.inc -gen-op-defs EXTRA_INCLUDES "${TOY_CH6_INCLUDE_DIR}")
mlir_tablegen(Dialect.h.inc -gen-dialect-decls EXTRA_INCLUDES "${TOY_CH6_INCLUDE_DIR}")
mlir_tablegen(Dialect.cpp.inc -gen-dialect-defs EXTRA_INCLUDES "${TOY_CH6_INCLUDE_DIR}")
add_public_tablegen_target(ToyCh6OpsIncGen)

# Most dialects should use add_mlir_interfaces().
set(LLVM_TARGET_DEFINITIONS ShapeInferenceInterface.td)
mlir_tablegen(ShapeInferenceOpInterfaces.h.inc -gen-op-interface-decls)
mlir_tablegen(ShapeInferenceOpInterfaces.cpp.inc -gen-op-interface-defs)
add_public_tablegen_target(ToyCh6ShapeInferenceInterfaceIncGen)
