#ifndef YUVMIX_VIDEO_MIX_YUV_C_H_
#define YUVMIX_VIDEO_MIX_YUV_C_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int yuvmix_fill_mode;
enum {
    YUVMIX_FILL_MODE_CONTAIN = 0,
    YUVMIX_FILL_MODE_COVER = 1
};

typedef enum yuvmix_status {
    YUVMIX_STATUS_OK = 0,
    YUVMIX_STATUS_INVALID_ARGUMENT = 1,
    YUVMIX_STATUS_BUFFER_TOO_SMALL = 2,
    YUVMIX_STATUS_OUT_OF_MEMORY = 3,
    YUVMIX_STATUS_FONT_ERROR = 4,
    YUVMIX_STATUS_LIBYUV_ERROR = 5,
    YUVMIX_STATUS_INTERNAL_ERROR = 6
} yuvmix_status;

typedef struct yuvmix_const_plane {
    const uint8_t* data;
    int stride;
    size_t size;
} yuvmix_const_plane;

typedef struct yuvmix_mutable_plane {
    uint8_t* data;
    int stride;
    size_t size;
} yuvmix_mutable_plane;

typedef struct yuvmix_i420_image {
    yuvmix_const_plane y;
    yuvmix_const_plane u;
    yuvmix_const_plane v;
    uint32_t width;
    uint32_t height;
} yuvmix_i420_image;

typedef struct yuvmix_mutable_i420_image {
    yuvmix_mutable_plane y;
    yuvmix_mutable_plane u;
    yuvmix_mutable_plane v;
    uint32_t width;
    uint32_t height;
} yuvmix_mutable_i420_image;

typedef struct yuvmix_rect {
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
} yuvmix_rect;

typedef struct yuvmix_source {
    yuvmix_i420_image image;
    yuvmix_rect destination;
    const char* display_name;
    yuvmix_fill_mode fill_mode;
    int is_highlight;

    uint8_t y_color;
    uint8_t u_color;
    uint8_t v_color;
    int is_fill_margin_color;

    yuvmix_i420_image network_quality_image;
    uint8_t alpha_network_quality;
    int is_network_quality;

    yuvmix_i420_image mic_status_image;
    uint8_t alpha_mic_status;
    int is_mic_status;

    yuvmix_i420_image camera_status_image;
    uint8_t alpha_camera_status;
    int is_camera_status;

    /* Caller must explicitly set the display_name Y value (0..255).
     * 235 is white and 16 is black in limited-range video.
     * Text rendering modifies only Y; U/V remain unchanged. No default.
     */
    uint8_t display_name_color_y;
} yuvmix_source;

typedef struct yuvmix_i420_blend_source {
    yuvmix_i420_image image;
    uint32_t x;
    uint32_t y;
    uint8_t alpha;
} yuvmix_i420_blend_source;

typedef struct yuvmix_i420_color {
    uint8_t y;
    uint8_t u;
    uint8_t v;
} yuvmix_i420_color;

typedef struct yuvmix_output {
    yuvmix_mutable_i420_image image;
    yuvmix_i420_color background_color;
} yuvmix_output;

typedef struct yuvmix_config {
    const char* font_path;
    uint32_t font_face_index;
    uint32_t font_size;
    uint32_t osd_left;
    uint32_t osd_bottom;
    uint32_t osd_gap;
} yuvmix_config;

typedef struct yuvmix_context yuvmix_context;

yuvmix_status yuvmix_context_create(const yuvmix_config* config,
                                    yuvmix_context** context);
void yuvmix_context_destroy(yuvmix_context* context);

/* Mixes borrowed I420 source views into output.
 *
 * Source destination rectangles must not overlap; this precondition is not
 * checked. Enabled icon views are validated and must remain valid for the call.
 * Icon images and output must use the same YUV matrix and range; color-space
 * compatibility cannot be checked. Integer flags use zero as false and any
 * nonzero value as true. Alpha 0 is transparent and 255 is opaque.
 */
yuvmix_status yuvmix_mix(yuvmix_context* context,
                         const yuvmix_source* sources,
                         size_t source_count,
                         yuvmix_output* output);

/* Alpha-blends pre-sized I420 sources directly into background.
 *
 * Every source and background must use the same YUV matrix and range. Source
 * width, height, x, and y must be even, and every source must fit completely
 * inside background. Source destination rectangles must not overlap, and no
 * source plane may alias a background plane; these caller preconditions are
 * not checked. Alpha 0 is transparent and 255 is opaque.
 *
 * sources may be NULL only when source_count is zero. There is no source-count
 * limit. On validation failure background is unchanged. On success only pixels
 * covered by sources are modified; plane padding is never written.
 */
yuvmix_status yuvmix_alpha_blend_i420(
    const yuvmix_i420_blend_source* sources,
    size_t source_count,
    yuvmix_mutable_i420_image* background);

#ifdef __cplusplus
}  /* extern "C" */
#endif

#endif  /* YUVMIX_VIDEO_MIX_YUV_C_H_ */
