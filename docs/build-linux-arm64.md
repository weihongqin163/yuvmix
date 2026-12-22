# 麒麟 V10 SP1 ARM64 动态库

目标系统：Kylin Linux Advanced Server V10 (Tercel) V10SP1，AArch64。

交付文件 `libyuvmix_video.so` 已静态编入 libyuv、FreeType、libstdc++ 和
libgcc；无需额外部署这些第三方动态库。仅依赖目标系统的 `libc.so.6` 和
`libm.so.6`。构建使用 glibc 2.27 sysroot，实际符号版本要求见
`verification.txt`。ARMv8-A 为基础指令集，ELF 按 64 KiB 页对齐，支持
4 KiB / 64 KiB 页的 ARM64 Linux。libyuv 根据运行时 CPU 能力选择 NEON、
dotprod、i8mm、SVE 内核；SME 已关闭。

已经通过 QEMU 模拟验证不等于已经在麒麟实体设备上验证。部署后可运行
`file libyuvmix_video.so`、`ldd libyuvmix_video.so` 并完成业务集成测试。

## 使用

交付包包括动态库、`include/video/` 头文件、构建清单、校验值和许可证。
在目标设备上使用 C API：

```sh
gcc app.c -I/path/to/package/include -L/path/to/package \
  -lyuvmix_video -o app
LD_LIBRARY_PATH=/path/to/package ./app
```

代码引用 `#include "video/mix_yuv_c.h"`。C++ 程序也可使用这个 C API；
若使用 C++ API，调用方需使用兼容 GCC C++11 string ABI 的编译配置。
OSD 绘字需要通过配置指定字体文件，库内未捆绑字体。
FreeType 的外部压缩、PNG、HarfBuzz、Brotli 支持已禁用；普通 TTF/OTF
文字渲染经过测试。

## 重新构建

在 Linux x86_64 主机上准备 CMake 3.20+、Make、Clang 21、Python 3、
binutils、curl、tar、bzip2 和 sha256sum，然后在仓库根目录执行：

```sh
bash scripts/build-linux-arm64.sh
```

脚本下载并校验固定版本的 Bootlin GCC 7.3 / glibc 2.27 工具链、libyuv
和 FreeType。Clang 21 使用同一套旧版 sysroot 编译新版 libyuv 的 ARM
内核，FreeType 和最终动态库使用 GCC 7.3 编译及链接。依赖均使用 PIC。

默认输出：

```text
build-linux-arm64/package/libyuvmix_video.so
build-linux-arm64/yuvmix-1.0.2-kylin-v10sp1-arm64.tar.gz
```

可通过 `YUVMIX_ARM64_BUILD_ROOT`、`YUVMIX_ARM64_WORK_ROOT` 和
`YUVMIX_BUILD_JOBS` 自定义输出目录、下载/源码目录和编译并行数。
本次构建复用了 `/tmp/yuvmix-arm64-work`，重新执行本次配置可用：

```sh
YUVMIX_ARM64_WORK_ROOT=/tmp/yuvmix-arm64-work bash scripts/build-linux-arm64.sh
```

## 验证

构建脚本自动检查 AArch64 架构、完整 C API 导出、外部依赖白名单、
glibc 符号版本不高于 2.27、无 GLIBCXX/CXXABI 动态版本要求及无构建目录
RPATH。可单独运行：

```sh
python3 scripts/verify-linux-arm64.py build-linux-arm64/package/libyuvmix_video.so
```

安装或准备 QEMU 用户态模拟器和 DejaVuSansMono 测试字体后：

```sh
YUVMIX_ARM64_WORK_ROOT=/tmp/yuvmix-arm64-work \
YUVMIX_QEMU_AARCH64=/path/to/qemu-aarch64-static \
bash scripts/test-linux-arm64.sh
```

测试脚本在 cortex-a53 模式运行全部 16 项测试，再让交付的 Release 动态库
分别在 cortex-a53 和 max 模式运行 C API 集成测试，覆盖混流、文字 OSD 和
alpha 混合。结果写入 `package/test-results.txt` 并更新交付压缩包。
`YUVMIX_TEST_FONT` 可指定其他测试字体；测试默认使用
`/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf`。

工具链说明：https://toolchains.bootlin.com/releases_aarch64.html
