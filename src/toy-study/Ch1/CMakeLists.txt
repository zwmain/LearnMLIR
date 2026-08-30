# For a better template to copy, see examples/standalone
set(LLVM_LINK_COMPONENTS
  Support
  )

add_toy_chapter(study-toyc-ch1
  toyc.cpp
  )
include_directories(include/)
target_link_libraries(study-toyc-ch1
  PRIVATE
    MLIRSupport)
