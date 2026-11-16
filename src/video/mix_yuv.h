#ifndef YUVMIX_VIDEO_MIX_YUV_H_
#define YUVMIX_VIDEO_MIX_YUV_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace yuvmix {

enum class FillMode {
    kContain,
    kCover,
};

enum class MixYuvStatus {
    kOk = 0,
    kInvalidArgument,
    kBufferTooSmall,
    kOutOfMemory,
    kFontError,
    kLibyuvError,
    kInternalError,
};

struct ConstPlane {
    const uint8_t* data;
    int stride;
    size_t size;
};

struct MutablePlane {
    uint8_t* data;
    int stride;
    size_t size;
};

struct I420ImageView {
    ConstPlane y;
    ConstPlane u;
    ConstPlane v;
    uint32_t width;
    uint32_t height;
};

struct MutableI420ImageView {
    MutablePlane y;
    MutablePlane u;
    MutablePlane v;
    uint32_t width;
    uint32_t height;
};

struct Rect {
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
};

struct MixSource {
    I420ImageView image;
    Rect destination;
    std::string display_name;
    FillMode fill_mode;
    bool is_highlight;

    uint8_t y_color;
    uint8_t u_color;
    uint8_t v_color;
    bool is_fill_margin_color;

    I420ImageView network_quality_image;
    uint8_t alpha_network_quality;
    bool is_network_quality;

    I420ImageView mic_status_image;
    uint8_t alpha_mic_status;
    bool is_mic_status;

    I420ImageView camera_status_image;
    uint8_t alpha_camera_status;
    bool is_camera_status;

    // Caller must explicitly set the display_name Y value (0..255).
    // 235 is white and 16 is black in limited-range video.
    // Text rendering modifies only Y; U/V remain unchanged. No default.
    uint8_t display_name_color_y;
};

struct I420BlendSource {
    I420ImageView image;
    uint32_t x;
    uint32_t y;
    uint8_t alpha;
};

struct I420Color {
    uint8_t y;
    uint8_t u;
    uint8_t v;
};

struct MixOutput {
    MutableI420ImageView image;
    I420Color background_color;
};

struct MixYuvConfig {
    std::string font_path;
    uint32_t font_face_index;
    uint32_t font_size;
    uint32_t osd_left;
    uint32_t osd_bottom;
    uint32_t osd_gap;
};

class MixYuvContext {
public:
    static MixYuvStatus Create(const MixYuvConfig& config,
                               std::unique_ptr<MixYuvContext>* context);
    ~MixYuvContext();

    MixYuvContext(const MixYuvContext&) = delete;
    MixYuvContext& operator=(const MixYuvContext&) = delete;

private:
    struct Impl;

    explicit MixYuvContext(std::unique_ptr<Impl> impl);

    std::unique_ptr<Impl> impl_;

    friend MixYuvStatus MixYuv(MixYuvContext*, const MixSource*, size_t,
                               MixOutput*);
#if defined(YUVMIX_TESTING)
    friend size_t MixYuvContextPreparedCapacity(const MixYuvContext&);
    friend size_t MixYuvContextGlyphCount(const MixYuvContext&);
#endif
};

// Mixes borrowed I420 source views into output.
//
// Source destination rectangles must not overlap; this precondition is not
// checked. Enabled icon views are validated and must remain valid for the call.
// Icon images and output must use the same YUV matrix and range; color-space
// compatibility cannot be checked. Integer alpha 0 is transparent and 255 is
// opaque.
MixYuvStatus MixYuv(MixYuvContext* context,
                    const MixSource* sources,
                    size_t source_count,
                    MixOutput* output);

// Alpha-blends pre-sized I420 sources directly into background.
//
// Every source and background must use the same YUV matrix and range. Source
// width, height, x, and y must be even, and each source must fit completely
// inside background. Source destination rectangles must not overlap, and no
// source plane may alias a background plane; these two caller preconditions
// are not checked. Alpha 0 is transparent and 255 is opaque.
//
// sources may be NULL only when source_count is zero. There is no source-count
// limit. On validation failure background is unchanged. On success only pixels
// covered by sources are modified; plane padding is never written.
MixYuvStatus AlphaBlendI420(const I420BlendSource* sources,
                            size_t source_count,
                            MutableI420ImageView* background);

#if defined(YUVMIX_TESTING)
size_t MixYuvContextPreparedCapacity(const MixYuvContext& context);
size_t MixYuvContextGlyphCount(const MixYuvContext& context);
#endif

}  // namespace yuvmix

#endif  // YUVMIX_VIDEO_MIX_YUV_H_
