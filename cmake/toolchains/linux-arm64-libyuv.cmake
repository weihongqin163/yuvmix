# Recent libyuv includes runtime-dispatched SVE/i8mm kernels. Compile those
# with Clang while retaining the same old glibc/GCC sysroot and C++ ABI.
include("${CMAKE_CURRENT_LIST_DIR}/linux-arm64.cmake")
find_program(YUVMIX_CLANG NAMES clang-21 REQUIRED)
find_program(YUVMIX_CLANGXX NAMES clang++-21 REQUIRED)
set(CMAKE_C_COMPILER "${YUVMIX_CLANG}")
set(CMAKE_CXX_COMPILER "${YUVMIX_CLANGXX}")
set(CMAKE_C_COMPILER_TARGET aarch64-buildroot-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET aarch64-buildroot-linux-gnu)
set(CMAKE_C_COMPILER_EXTERNAL_TOOLCHAIN "${YUVMIX_ARM64_TOOLCHAIN_ROOT}")
set(CMAKE_CXX_COMPILER_EXTERNAL_TOOLCHAIN "${YUVMIX_ARM64_TOOLCHAIN_ROOT}")
set(CMAKE_SYSROOT "${CMAKE_FIND_ROOT_PATH}")
