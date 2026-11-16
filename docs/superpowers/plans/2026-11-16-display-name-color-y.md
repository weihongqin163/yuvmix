# Display Name Y Color Implementation Plan

> Execute inline in the current dev workspace, as requested in this session.

**Goal:** Let each source explicitly choose display name Y through one required
`uint8_t display_name_color_y` field, without changing U/V.

**Architecture:** Copy the C field to `MixSource`, snapshot it in `OsdPlan`, and
pass it as a required argument to the FreeType drawing functions. Keep the glyph
cache independent of color and preserve the existing coverage arithmetic.

**Tech Stack:** C11, C++11, FreeType, CMake, CTest.

## 1. Establish regression coverage

- [x] Extend `tests/unit/freetype_osd_test.cc` to pass an explicit color and test
  exact synthetic coverage for 0, 16, 128, 235, and 255 on a white Y background.
- [x] Extend `tests/unit/i420_osd_test.cc` to prepare two different text colors
  before drawing and verify each plan keeps its own color and preserves U/V.
- [x] Extend `tests/integration/mix_yuv_c_api_test.c` with a `uint8_t` type check
  and real two-source rendering for the same target values and unchanged U/V.
- [x] Run `cmake --build build-release --target freetype_osd_test i420_osd_test
  mix_yuv_c_api_test -j 4`; confirm the new API is missing before implementation.

## 2. Implement the approved API

- [x] Append the field and its mandatory-setting comment in
  `src/video/mix_yuv_c.h` and `src/video/mix_yuv.h`:

  ```c
  /* Caller must set: 235 is white, 16 is black. Only Y is modified. */
  uint8_t display_name_color_y;
  ```

- [x] Copy `sources[i].display_name_color_y` in `src/video/mix_yuv_c.cc`.
- [x] Add the same field to `OsdPlan` in `src/video/i420_osd.h`, assign it in
  `Prepare`, and pass it from `Draw` in `src/video/i420_osd.cc`.
- [x] Require `uint8_t color_y` before the output parameter of `DrawText` and
  `DrawTextAt` in `src/video/freetype_osd.h/.cc`; replace the fixed 235 target
  with `coverage * color_y` without changing the remaining blend formula.
- [x] Update direct callers in the unit tests, C integration test, C++ four-source
  integration test, and `tests/performance/mix_yuv_benchmark.cc` to explicitly
  select 235 where existing white rendering should be preserved.

## 3. Verify and review

- [x] Build all targets with `cmake --build build-release -j 4` and run
  `ctest --test-dir build-release --output-on-failure`.
- [x] Build all targets with `cmake --build build-sanitize -j 4` and run
  `ctest --test-dir build-sanitize --output-on-failure`.
- [x] Run `git diff --check` and review API, mapping, blend, and caller diffs.
- [x] Report the field usage, test results, and rebuild requirement without
  committing or pushing changes.

## Verification Notes

The existing build caches referenced a removed `/private/tmp/yuvmix-libyuv-build/libyuv.a`.
Rebuilt that archive from the local libyuv source into the original temporary
build path; no dependency sources or repository build settings were changed.

Before replacing the fixed 235 blend target, all three targeted rendering tests
failed on the new color assertions. After implementation, both complete suites
passed: Release 15/15, ASan+UBSan 15/15. These local builds use development
dependencies (`YUVMIX_LINK_DEPS_STATIC=OFF`), not distribution packages.

Independent review found no correctness or missed-call-site issues. On the local
C ABI, `yuvmix_source` grows from 384 to 392 bytes, confirming that consumers
must rebuild rather than mix an old structure layout with the new library.
