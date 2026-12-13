# For a better template to copy, see examples/standalone
set(LLVM_LINK_COMPONENTS
  Support
  )

file(GLOB_RECURSE TOY_CH1_SRCS CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
  )

add_toy_reference_chapter(toyc-ch1
  ${TOY_CH1_SRCS}
  )

target_include_directories(toyc-ch1 PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  )

target_link_libraries(toyc-ch1
  PRIVATE
    MLIRSupport)
