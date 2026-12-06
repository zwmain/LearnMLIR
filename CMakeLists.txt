cmake_minimum_required(VERSION 3.20.0)
project(LearnMLIR LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17 CACHE STRING "C++ standard to conform to")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
  add_compile_options(/utf-8)
  add_compile_definitions(_SILENCE_NONFLOATING_COMPLEX_DEPRECATION_WARNING)
endif()

find_package(MLIR REQUIRED CONFIG)
find_package(LLVM REQUIRED CONFIG)

# The LLVM/MLIR libraries in llvm-build are built Release, i.e. against the
# release C runtime (/MD). MSVC's debug runtime (/MDd) defines _DEBUG and sets
# _ITERATOR_DEBUG_LEVEL=2, which changes the ABI of std containers; linking our
# objects against LLVM's release objects then fails with LNK2038.
#
# So pin the runtime library to MultiThreadedDLL for every build type. This is
# purely an ABI choice for the third-party dependency: a Debug build still
# compiles *our* code with /Od /Zi /RTC1 and full PDBs -- it just links the
# release CRT, which is what LLVM requires. Debugging our own code is
# unaffected, we simply never step into LLVM.
#
# Must come after find_package: LLVMConfig.cmake clears this variable.
if(MSVC)
  if(DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND
     NOT CMAKE_MSVC_RUNTIME_LIBRARY STREQUAL "MultiThreadedDLL")
    message(STATUS "Overriding CMAKE_MSVC_RUNTIME_LIBRARY="
      "'${CMAKE_MSVC_RUNTIME_LIBRARY}' -> 'MultiThreadedDLL' "
      "(${LLVM_PACKAGE_VERSION} in llvm-build was built ${LLVM_BUILD_TYPE})")
  endif()
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL" CACHE STRING
      "MSVC runtime; pinned to /MD because LLVM is built Release" FORCE)
endif()

message(STATUS "Using MLIRConfig.cmake in: ${MLIR_DIR}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

list(APPEND CMAKE_MODULE_PATH "${MLIR_CMAKE_DIR}")
list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")

include(TableGen)
include(AddLLVM)
include(AddMLIR)
include(HandleLLVMOptions)

set(LLVM_RUNTIME_OUTPUT_INTDIR ${CMAKE_BINARY_DIR}/bin)
set(LLVM_LIBRARY_OUTPUT_INTDIR ${CMAKE_BINARY_DIR}/lib)

include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${MLIR_INCLUDE_DIRS})
link_directories(${LLVM_BUILD_LIBRARY_DIR})
add_definitions(${LLVM_DEFINITIONS})

add_subdirectory(src/toy)
add_subdirectory(src/toy-study)


