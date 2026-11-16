# Display Name Y Color

## Confirmed API

Append `uint8_t display_name_color_y` to both `yuvmix_source` and `MixSource`.
Callers must explicitly set this field: 235 means white and 16 means black in
limited-range video. All byte values, including 0 and 255, are used directly.
There is no default, sentinel, enable flag, clamp, or U/V modification.
Zero-initializing a source without assigning this field selects Y=0.

```c
yuvmix_source source = {0};
source.display_name = "Alice";
source.display_name_color_y = 16; /* Black text; 235 selects white. */
```

## Rendering

The C adapter copies the field to `MixSource`. `OsdRenderer::Prepare` stores
it in each `OsdPlan`; `Draw` passes that value to `FreeTypeOsd::DrawTextAt`.
Both FreeType drawing entry points require an explicit Y value. Blend each
covered Y sample as `(coverage * color_y + (255 - coverage) * old_y + 127) / 255`.
Glyph caching, layout, clipping, icons, margins, highlights, and U/V stay unchanged.
Different sources and subsequent frames can use independent colors without
recreating the context or glyph cache.

## Integration and Verification

Update repository callers to explicitly select 235 when preserving their existing
white text. Public header comments document the mandatory field and Y-only
behavior. Consumers must rebuild against the new C/C++ structure definitions;
binary compatibility with old source structures is not guaranteed.

Verify exact synthetic glyph coverage for 0, 16, intermediate gray, 235, and 255,
including clipping, U/V preservation, guards, and padding. Verify independent
prepared source colors and propagation through the public C API. Build and run
the existing Release and sanitizer suites.
