#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "video/mix_yuv_c.h"

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ != 201112L
#error "mix_yuv_c_api_test must be compiled as C11"
#endif

#ifndef __STRICT_ANSI__
#error "mix_yuv_c_api_test must be compiled in strict mode"
#endif

#ifndef YUVMIX_TEST_FONT
#error "YUVMIX_TEST_FONT must name a deterministic test font"
#endif

static int failures = 0;

#define EXPECT_TRUE(condition)                                                \
    do {                                                                      \
        if (!(condition)) {                                                   \
            fprintf(stderr, "%s:%d: expected %s\n", __FILE__, __LINE__,      \
                    #condition);                                              \
            ++failures;                                                       \
        }                                                                     \
    } while (0)

#define EXPECT_STATUS(expected, expression)                                  \
    do {                                                                      \
        const yuvmix_status actual_status = (expression);                     \
        if (actual_status != (expected)) {                                    \
            fprintf(stderr, "%s:%d: expected status %d, got %d\n", __FILE__, \
                    __LINE__, (int)(expected), (int)actual_status);            \
            ++failures;                                                       \
        }                                                                     \
    } while (0)

typedef yuvmix_status (*yuvmix_context_create_fn)(const yuvmix_config*,
                                                   yuvmix_context**);
typedef void (*yuvmix_context_destroy_fn)(yuvmix_context*);
typedef yuvmix_status (*yuvmix_mix_fn)(yuvmix_context*,
                                       const yuvmix_source*,
                                       size_t,
                                       yuvmix_output*);
typedef yuvmix_status (*yuvmix_alpha_blend_i420_fn)(
    const yuvmix_i420_blend_source*,
    size_t,
    yuvmix_mutable_i420_image*);

_Static_assert(_Generic(&yuvmix_context_create,
                        yuvmix_context_create_fn: 1,
                        default: 0),
               "yuvmix_context_create signature changed");
_Static_assert(_Generic(&yuvmix_context_destroy,
                        yuvmix_context_destroy_fn: 1,
                        default: 0),
               "yuvmix_context_destroy signature changed");
_Static_assert(_Generic(&yuvmix_mix, yuvmix_mix_fn: 1, default: 0),
               "yuvmix_mix signature changed");
_Static_assert(_Generic(&yuvmix_alpha_blend_i420,
                        yuvmix_alpha_blend_i420_fn: 1,
                        default: 0),
               "yuvmix_alpha_blend_i420 signature changed");
_Static_assert(_Generic(((yuvmix_source*)0)->fill_mode,
                        int: 1,
                        default: 0),
               "yuvmix_source.fill_mode must have int type");
_Static_assert(_Generic(((yuvmix_source*)0)->display_name_color_y,
                        uint8_t: 1,
                        default: 0),
               "display_name_color_y must have uint8_t type");
_Static_assert(_Generic(((yuvmix_config*)0)->osd_gap,
                        uint32_t: 1,
                        default: 0),
               "yuvmix_config.osd_gap must have uint32_t type");
_Static_assert(_Generic(((yuvmix_source*)0)->is_fill_margin_color,
                        int: 1,
                        default: 0),
               "is_fill_margin_color must have int type");
_Static_assert(_Generic(((yuvmix_source*)0)->is_network_quality,
                        int: 1,
                        default: 0),
               "is_network_quality must have int type");
_Static_assert(_Generic(((yuvmix_source*)0)->is_mic_status,
                        int: 1,
                        default: 0),
               "is_mic_status must have int type");
_Static_assert(_Generic(((yuvmix_source*)0)->is_camera_status,
                        int: 1,
                        default: 0),
               "is_camera_status must have int type");

typedef struct owned_i420 {
    uint8_t* y;
    uint8_t* u;
    uint8_t* v;
    uint32_t width;
    uint32_t height;
    size_t y_size;
    size_t u_size;
    size_t v_size;
} owned_i420;

static void owned_i420_destroy(owned_i420* image) {
    if (image == NULL) {
        return;
    }
    free(image->y);
    free(image->u);
    free(image->v);
    memset(image, 0, sizeof(*image));
}

static int owned_i420_create(uint32_t width,
                             uint32_t height,
                             owned_i420* image) {
    const size_t chroma_width = width / 2;
    const size_t chroma_height = height / 2;

    if (image == NULL) {
        return 0;
    }
    memset(image, 0, sizeof(*image));
    image->width = width;
    image->height = height;
    image->y_size = (size_t)width * height;
    image->u_size = chroma_width * chroma_height;
    image->v_size = chroma_width * chroma_height;
    image->y = (uint8_t*)malloc(image->y_size);
    image->u = (uint8_t*)malloc(image->u_size);
    image->v = (uint8_t*)malloc(image->v_size);
    if (image->y == NULL || image->u == NULL || image->v == NULL) {
        owned_i420_destroy(image);
        return 0;
    }
    return 1;
}

static void owned_i420_fill(owned_i420* image,
                            uint8_t y,
                            uint8_t u,
                            uint8_t v) {
    memset(image->y, y, image->y_size);
    memset(image->u, u, image->u_size);
    memset(image->v, v, image->v_size);
}

static yuvmix_i420_image owned_i420_const_view(const owned_i420* image) {
    yuvmix_i420_image view;

    view.y.data = image->y;
    view.y.stride = (int)image->width;
    view.y.size = image->y_size;
    view.u.data = image->u;
    view.u.stride = (int)(image->width / 2);
    view.u.size = image->u_size;
    view.v.data = image->v;
    view.v.stride = (int)(image->width / 2);
    view.v.size = image->v_size;
    view.width = image->width;
    view.height = image->height;
    return view;
}

static yuvmix_mutable_i420_image owned_i420_mutable_view(owned_i420* image) {
    yuvmix_mutable_i420_image view;

    view.y.data = image->y;
    view.y.stride = (int)image->width;
    view.y.size = image->y_size;
    view.u.data = image->u;
    view.u.stride = (int)(image->width / 2);
    view.u.size = image->u_size;
    view.v.data = image->v;
    view.v.stride = (int)(image->width / 2);
    view.v.size = image->v_size;
    view.width = image->width;
    view.height = image->height;
    return view;
}

static void expect_color(const owned_i420* image,
                         uint32_t x,
                         uint32_t y,
                         uint8_t expected_y,
                         uint8_t expected_u,
                         uint8_t expected_v) {
    const size_t y_offset = (size_t)y * image->width + x;
    const size_t uv_offset =
        (size_t)(y / 2) * (image->width / 2) + x / 2;

    EXPECT_TRUE(image->y[y_offset] == expected_y);
    EXPECT_TRUE(image->u[uv_offset] == expected_u);
    EXPECT_TRUE(image->v[uv_offset] == expected_v);
}

static int has_chroma(const owned_i420* image,
                      uint32_t x,
                      uint32_t y,
                      uint32_t width,
                      uint32_t height,
                      uint8_t expected_u,
                      uint8_t expected_v) {
    uint32_t row;
    for (row = y / 2; row < (y + height) / 2; ++row) {
        uint32_t column;
        for (column = x / 2; column < (x + width) / 2; ++column) {
            const size_t offset =
                (size_t)row * (image->width / 2) + column;
            if (image->u[offset] == expected_u &&
                image->v[offset] == expected_v) {
                return 1;
            }
        }
    }
    return 0;
}

static int owned_i420_write(const owned_i420* image, const char* path) {
    FILE* file = fopen(path, "wb");
    int write_ok;

    if (file == NULL) {
        fprintf(stderr, "failed to open output file: %s\n", path);
        return 0;
    }

    write_ok = fwrite(image->y, 1, image->y_size, file) == image->y_size &&
               fwrite(image->u, 1, image->u_size, file) == image->u_size &&
               fwrite(image->v, 1, image->v_size, file) == image->v_size;
    if (fclose(file) != 0) {
        write_ok = 0;
    }
    if (!write_ok) {
        fprintf(stderr, "failed to write output file: %s\n", path);
        return 0;
    }

    printf("wrote %ux%u I420 frame to %s\n",
           image->width,
           image->height,
           path);
    return 1;
}

static void test_display_name_color(yuvmix_context* context) {
    owned_i420 input = {0};
    owned_i420 canvas = {0};
    yuvmix_source sources[2] = {{0}};
    yuvmix_output output = {0};
    const uint8_t colors[] = {16, 128, 235, 0, 255};
    size_t i;
    if (!owned_i420_create(64, 64, &input) ||
        !owned_i420_create(128, 64, &canvas)) {
        EXPECT_TRUE(0);
        goto cleanup;
    }
    owned_i420_fill(&input, 235, 73, 181);
    for (i = 0; i < 2; ++i) {
        sources[i].image = owned_i420_const_view(&input);
        sources[i].destination = (yuvmix_rect){(uint32_t)i * 64, 0, 64, 64};
        sources[i].display_name = "M";
        sources[i].display_name_color_y = 235;
        sources[i].fill_mode = YUVMIX_FILL_MODE_CONTAIN;
    }
    output.image = owned_i420_mutable_view(&canvas);
    output.background_color = (yuvmix_i420_color){16, 128, 128};
    for (i = 0; i < sizeof(colors) / sizeof(colors[0]); ++i) {
        uint32_t x, y;
        int saw_target = 0;
        sources[0].display_name_color_y = colors[i];
        EXPECT_STATUS(YUVMIX_STATUS_OK,
                      yuvmix_mix(context, sources, 2, &output));
        for (y = 0; y < 64; ++y) {
            for (x = 0; x < 64; ++x) {
                const uint8_t actual = canvas.y[(size_t)y * 128 + x];
                if (colors[i] <= 235) {
                    EXPECT_TRUE(actual >= colors[i] && actual <= 235);
                } else {
                    EXPECT_TRUE(actual >= 235 && actual <= colors[i]);
                }
                saw_target = saw_target || actual == colors[i];
                EXPECT_TRUE(canvas.y[(size_t)y * 128 + x + 64] == 235);
            }
        }
        EXPECT_TRUE(saw_target);
        for (x = 0; x < canvas.u_size; ++x) {
            EXPECT_TRUE(canvas.u[x] == 73);
            EXPECT_TRUE(canvas.v[x] == 181);
        }
    }
cleanup:
    owned_i420_destroy(&input);
    owned_i420_destroy(&canvas);
}

int main(int argc, char* argv[]) {
    yuvmix_config config = {
        .font_path = YUVMIX_TEST_FONT,
        .font_face_index = 0,
        .font_size = 32,
        .osd_left = 16,
        .osd_bottom = 16,
        .osd_gap = 4,
    };
    owned_i420 source_images[4] = {{0}};
    owned_i420 network_icon = {0};
    owned_i420 mic_icon = {0};
    owned_i420 camera_icon = {0};
    owned_i420 output_image = {0};
    yuvmix_source sources[4] = {{0}};
    yuvmix_output output = {0};
    yuvmix_context* context = (yuvmix_context*)(uintptr_t)1;
    const char* output_path = NULL;
    size_t i;

    if (argc > 2) {
        fprintf(stderr, "usage: %s [output.yuv]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        output_path = argv[1];
    }

    EXPECT_TRUE(YUVMIX_STATUS_OK == 0);
    EXPECT_TRUE(YUVMIX_STATUS_INTERNAL_ERROR == 6);
    EXPECT_TRUE(YUVMIX_FILL_MODE_CONTAIN == 0);
    EXPECT_TRUE(YUVMIX_FILL_MODE_COVER == 1);

    EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                  yuvmix_context_create(NULL, &context));
    EXPECT_TRUE(context == NULL);

    EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                  yuvmix_context_create(&config, NULL));

    config.font_path = NULL;
    context = (yuvmix_context*)(uintptr_t)1;
    EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                  yuvmix_context_create(&config, &context));
    EXPECT_TRUE(context == NULL);

    config.font_path = YUVMIX_TEST_FONT;
    EXPECT_STATUS(YUVMIX_STATUS_OK, yuvmix_context_create(&config, &context));
    EXPECT_TRUE(context != NULL);
    if (context == NULL) {
        goto cleanup;
    }
    test_display_name_color(context);

    for (i = 0; i < 4; ++i) {
        const uint32_t source_height = i == 0 ? 320 : 360;
        if (!owned_i420_create(640, source_height, &source_images[i])) {
            fprintf(stderr, "failed to allocate source %zu\n", i);
            ++failures;
            goto cleanup;
        }
    }
    if (!owned_i420_create(1280, 720, &output_image)) {
        fprintf(stderr, "failed to allocate output\n");
        ++failures;
        goto cleanup;
    }
    if (!owned_i420_create(16, 16, &network_icon) ||
        !owned_i420_create(12, 16, &mic_icon) ||
        !owned_i420_create(20, 12, &camera_icon)) {
        fprintf(stderr, "failed to allocate OSD icons\n");
        ++failures;
        goto cleanup;
    }

    owned_i420_fill(&source_images[0], 63, 102, 240);
    owned_i420_fill(&source_images[1], 32, 240, 118);
    owned_i420_fill(&source_images[2], 219, 16, 138);
    owned_i420_fill(&source_images[3], 173, 42, 26);
    owned_i420_fill(&network_icon, 210, 40, 220);
    owned_i420_fill(&mic_icon, 180, 200, 30);
    owned_i420_fill(&camera_icon, 70, 150, 90);
    {
        yuvmix_i420_blend_source blend_source = {0};
        yuvmix_mutable_i420_image blend_background;

        owned_i420_fill(&output_image, 16, 128, 128);
        blend_source.image = owned_i420_const_view(&source_images[0]);
        blend_source.x = 0;
        blend_source.y = 0;
        blend_source.alpha = 128;
        blend_background = owned_i420_mutable_view(&output_image);

        EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                      yuvmix_alpha_blend_i420(NULL, 1,
                                              &blend_background));
        EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                      yuvmix_alpha_blend_i420(&blend_source, 1, NULL));
        EXPECT_STATUS(YUVMIX_STATUS_OK,
                      yuvmix_alpha_blend_i420(NULL, 0,
                                              &blend_background));
        EXPECT_STATUS(YUVMIX_STATUS_OK,
                      yuvmix_alpha_blend_i420(&blend_source, 1,
                                              &blend_background));
        expect_color(&output_image, 320, 180, 40, 115, 184);
        expect_color(&output_image, 960, 540, 16, 128, 128);
    }
    for (i = 0; i < 4; ++i) {
        sources[i].image = owned_i420_const_view(&source_images[i]);
        sources[i].display_name_color_y = 235;
        sources[i].destination.x = (uint32_t)(i % 2) * 640;
        sources[i].destination.y = (uint32_t)(i / 2) * 360;
        sources[i].destination.w = 640;
        sources[i].destination.h = 360;
        sources[i].fill_mode =
            (i % 2) == 0 ? YUVMIX_FILL_MODE_CONTAIN : YUVMIX_FILL_MODE_COVER;
    }
    sources[0].display_name = "source-1";
    sources[1].display_name = "source-2";
    sources[2].display_name = "source-3";
    sources[3].display_name = NULL;
    sources[0].is_highlight = 1;
    sources[0].y_color = 20;
    sources[0].u_color = 90;
    sources[0].v_color = 170;
    sources[0].is_fill_margin_color = 7;
    sources[0].network_quality_image =
        owned_i420_const_view(&network_icon);
    sources[0].alpha_network_quality = 255;
    sources[0].is_network_quality = -1;
    sources[0].mic_status_image = owned_i420_const_view(&mic_icon);
    sources[0].alpha_mic_status = 128;
    sources[0].is_mic_status = 2;
    sources[0].camera_status_image = owned_i420_const_view(&camera_icon);
    sources[0].alpha_camera_status = 255;
    sources[0].is_camera_status = 1;

    output.image = owned_i420_mutable_view(&output_image);
    output.background_color.y = 16;
    output.background_color.u = 128;
    output.background_color.v = 128;

    EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                  yuvmix_mix(NULL, sources, 4, &output));
    EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                  yuvmix_mix(context, NULL, 1, &output));
    EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                  yuvmix_mix(context, sources, 4, NULL));

    sources[1].fill_mode = 99;
    EXPECT_STATUS(YUVMIX_STATUS_INVALID_ARGUMENT,
                  yuvmix_mix(context, sources, 4, &output));
    sources[1].fill_mode = YUVMIX_FILL_MODE_COVER;

    {
        const yuvmix_status mix_status =
            yuvmix_mix(context, sources, 4, &output);
        EXPECT_STATUS(YUVMIX_STATUS_OK, mix_status);
        if (mix_status == YUVMIX_STATUS_OK && output_path != NULL) {
            EXPECT_TRUE(owned_i420_write(&output_image, output_path));
        }
    }
    expect_color(&output_image, 320, 180, 63, 102, 240);
    expect_color(&output_image, 960, 180, 32, 240, 118);
    expect_color(&output_image, 320, 540, 219, 16, 138);
    expect_color(&output_image, 960, 540, 173, 42, 26);
    expect_color(&output_image, 10, 10, 20, 90, 170);
    {
        const uint8_t mic_u =
            (uint8_t)((200u * 128u + 102u * 127u + 127u) / 255u);
        const uint8_t mic_v =
            (uint8_t)((30u * 128u + 240u * 127u + 127u) / 255u);
        EXPECT_TRUE(has_chroma(&output_image, 0, 0, 640, 360, 40, 220));
        EXPECT_TRUE(has_chroma(&output_image, 0, 0, 640, 360,
                               mic_u, mic_v));
        EXPECT_TRUE(has_chroma(&output_image, 0, 0, 640, 360, 150, 90));
    }

cleanup:
    yuvmix_context_destroy(context);
    yuvmix_context_destroy(NULL);
    for (i = 0; i < 4; ++i) {
        owned_i420_destroy(&source_images[i]);
    }
    owned_i420_destroy(&network_icon);
    owned_i420_destroy(&mic_icon);
    owned_i420_destroy(&camera_icon);
    owned_i420_destroy(&output_image);

    return failures == 0 ? 0 : 1;
}
