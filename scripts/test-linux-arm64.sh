#!/usr/bin/env bash
set -euo pipefail
repo_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
build_root=${YUVMIX_ARM64_BUILD_ROOT:-"$repo_root/build-linux-arm64"}
work_root=${YUVMIX_ARM64_WORK_ROOT:-"$build_root/work"}
export YUVMIX_ARM64_TOOLCHAIN_ROOT="$work_root/aarch64--glibc--stable-2018.11-1"
qemu=${YUVMIX_QEMU_AARCH64:-qemu-aarch64}
font=${YUVMIX_TEST_FONT:-/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf}
sysroot="$YUVMIX_ARM64_TOOLCHAIN_ROOT/aarch64-buildroot-linux-gnu/sysroot"
test_root="$build_root/test-build"
cmake -S "$repo_root" -B "$test_root" \
    -DCMAKE_TOOLCHAIN_FILE="$repo_root/cmake/toolchains/linux-arm64.cmake" \
    "-DCMAKE_CROSSCOMPILING_EMULATOR=$qemu;-cpu;cortex-a53;-L;$sysroot" \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
    '-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc' \
    -DYUVMIX_LINK_DEPS_STATIC=ON -DYUVMIX_STATIC_CXX_RUNTIME=ON \
    -DYUVMIX_DEPS_ROOT="$build_root/deps" -DYUVMIX_TEST_FONT="$font"
cmake --build "$test_root" --parallel "${YUVMIX_BUILD_JOBS:-8}"
ctest --test-dir "$test_root" --output-on-failure --timeout 120 \
    | tee "$build_root/package/test-results.txt"
# Exercise the actual BUILD_TESTING=OFF delivery artifact, including OSD/font
# rendering and alpha blending, with both baseline and newer CPU features.
for cpu in cortex-a53 max; do
    for test_name in mix_yuv_c_api_test i420_alpha_blend_c_api_test; do
        "$qemu" -cpu "$cpu" -L "$sysroot" \
            -E "LD_LIBRARY_PATH=$build_root/package" "$test_root/tests/$test_name"
        printf 'Delivery library: %s passed (QEMU CPU %s)\n' "$test_name" "$cpu" \
            | tee -a "$build_root/package/test-results.txt"
    done
done
tar -czf "$build_root/yuvmix-1.0.2-kylin-v10sp1-arm64.tar.gz" -C "$build_root/package" .
