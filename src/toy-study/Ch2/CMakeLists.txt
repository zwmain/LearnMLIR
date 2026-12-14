# For a better template to copy, see examples/standalone
set(LLVM_LINK_COMPONENTS
    Support
)

# 在当前 CMakeLists.txt 所在目录递归查找所有 .cpp 文件，结果存入 STUDY_TOY_CH2_SRCS
file(GLOB_RECURSE STUDY_TOY_CH2_SRCS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_toy_study_chapter(study-toyc-ch2
    ${STUDY_TOY_CH2_SRCS}
)

target_include_directories(study-toyc-ch2 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(study-toyc-ch2
    PRIVATE
    MLIRSupport
)
