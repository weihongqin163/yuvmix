#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
build_root=${YUVMIX_ARM64_BUILD_ROOT:-"$repo_root/build-linux-arm64"}
work_root=${YUVMIX_ARM64_WORK_ROOT:-"$build_root/work"}
mkdir -p "$build_root" "$work_root/downloads"
build_root=$(cd "$build_root" && pwd)
work_root=$(cd "$work_root" && pwd)
jobs=${YUVMIX_BUILD_JOBS:-8}
toolchain_name=aarch64--glibc--stable-2018.11-1
libyuv_revision=b56492e2dfc064f65ef27fed9c45d9bbfc2e2ad2
export YUVMIX_ARM64_TOOLCHAIN_ROOT="$work_root/$toolchain_name"
deps_root="$build_root/deps"

fetch_extract() {
    local name=$1 checksum=$2 url=$3 directory=$4
    local archive="$work_root/downloads/$name"
    if [[ ! -f "$archive" ]]; then
        curl -sSL --fail --retry 2 --connect-timeout 20 -o "$archive.part" "$url"
        mv "$archive.part" "$archive"
    fi
    printf '%s  %s\n' "$checksum" "$archive" | sha256sum -c -
    if [[ ! -d "$work_root/$directory" ]]; then
        tar -xf "$archive" -C "$work_root"
    fi
}

fetch_extract "$toolchain_name.tar.bz2" \
    abae0522480b9f37ff6cee4249e147e7cb78e1997cc6f76dba7e0fb8ec04221d \
    "https://toolchains.bootlin.com/downloads/releases/toolchains/aarch64/tarballs/$toolchain_name.tar.bz2" "$toolchain_name"
fetch_extract libyuv.tar.gz \
    4e13b31588ed77fd9282c722ac369f5ad902d7b1989e5ced25c9d92b1852d89c \
    "https://codeload.github.com/lemenkov/libyuv/tar.gz/$libyuv_revision" "libyuv-$libyuv_revision"
fetch_extract freetype.tar.gz \
    bc5c898e4756d373e0d991bab053036c5eb2aa7c0d5c67e8662ddc6da40c4103 \
    https://codeload.github.com/freetype/freetype/tar.gz/refs/tags/VER-2-13-3 freetype-VER-2-13-3

# SME requires a newer compiler runtime than the target baseline.
cmake -S "$work_root/libyuv-$libyuv_revision" -B "$build_root/libyuv-build" \
    -DCMAKE_TOOLCHAIN_FILE="$repo_root/cmake/toolchains/linux-arm64-libyuv.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    -DCAN_COMPILE_SME=OFF \
    -DCMAKE_DISABLE_FIND_PACKAGE_JPEG=ON
cmake --build "$build_root/libyuv-build" --target yuv --parallel "$jobs"
mkdir -p "$deps_root/include" "$deps_root/lib"
cp -R "$work_root/libyuv-$libyuv_revision/include/." "$deps_root/include/"
cp "$build_root/libyuv-build/libyuv.a" "$deps_root/lib/"

cmake -S "$work_root/freetype-VER-2-13-3" -B "$build_root/freetype-build" \
    -DCMAKE_TOOLCHAIN_FILE="$repo_root/cmake/toolchains/linux-arm64.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$deps_root" \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF \
    -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON \
    -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON
cmake --build "$build_root/freetype-build" --parallel "$jobs"
cmake --install "$build_root/freetype-build"

cmake -S "$repo_root" -B "$build_root/release-build" \
    -DCMAKE_TOOLCHAIN_FILE="$repo_root/cmake/toolchains/linux-arm64.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    -DYUVMIX_LINK_DEPS_STATIC=ON -DYUVMIX_STATIC_CXX_RUNTIME=ON \
    -DYUVMIX_DEPS_ROOT="$deps_root"
cmake --build "$build_root/release-build" --parallel "$jobs"

package_root="$build_root/package"
mkdir -p "$package_root/include/video" "$package_root/LICENSES"
cp "$build_root/release-build/libyuvmix_video.so" "$package_root/"
cp "$repo_root"/src/video/*.h "$package_root/include/video/"
cp "$work_root/libyuv-$libyuv_revision/LICENSE" "$package_root/LICENSES/libyuv-LICENSE"
cp "$work_root/libyuv-$libyuv_revision/PATENTS" "$package_root/LICENSES/libyuv-PATENTS"
cp "$work_root/freetype-VER-2-13-3/LICENSE.TXT" "$package_root/LICENSES/FreeType-LICENSE.TXT"
cp "$work_root/freetype-VER-2-13-3/docs/FTL.TXT" "$package_root/LICENSES/FreeType-FTL.TXT"
cp "$work_root/freetype-VER-2-13-3/docs/GPLv2.TXT" "$package_root/LICENSES/FreeType-GPLv2.TXT"
# libstdc++/libgcc are distributed under GPLv3 with the GCC Runtime Library Exception.
cp "$repo_root/third_party/licenses/gcc7/COPYING3" "$package_root/LICENSES/GCC-COPYING3"
cp "$repo_root/third_party/licenses/gcc7/COPYING.RUNTIME" "$package_root/LICENSES/GCC-COPYING.RUNTIME"
python3 "$repo_root/scripts/verify-linux-arm64.py" "$package_root/libyuvmix_video.so" \
    | tee "$package_root/verification.txt"
cp "$repo_root/docs/build-linux-arm64.md" "$package_root/README.md"
cat > "$package_root/MANIFEST.md" <<EOF
# ARM64 build manifest

- Target: Kylin Linux Advanced Server V10 (Tercel) SP1, ARM64
- Source commit: $(git -C "$repo_root" rev-parse HEAD) plus local ARM64 build changes
- Toolchain: Bootlin $toolchain_name, GCC 7.3.0, glibc 2.27 sysroot
- libyuv compiler: $(clang++-21 --version | head -1)
- libyuv revision: $libyuv_revision (JPEG and SME disabled)
- FreeType: 2.13.3, zlib/bzip2/png/harfbuzz/brotli disabled
- Statically included: libyuv, FreeType, libstdc++, libgcc
- Build: Release, PIC dependencies, ARMv8-A baseline, 64 KiB ELF load alignment
- Library: BUILD_TESTING=OFF, no sanitizer or test hooks
- ABI: GCC default C++11 string ABI; C API recommended across toolchains
- Fonts: supply a readable font file to the OSD API; no font is bundled
- Compatibility checks: see verification.txt; QEMU results are generated by the test script
- Real Kylin device testing: not performed on this build host
EOF
(cd "$package_root" && sha256sum libyuvmix_video.so > SHA256SUMS)
tar -czf "$build_root/yuvmix-1.0.2-kylin-v10sp1-arm64.tar.gz" -C "$package_root" .
printf 'ARM64 package: %s\n' "$package_root"
