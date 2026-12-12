#ifndef TEXT_RENDERER_H
#define TEXT_RENDERER_H

#ifdef __cplusplus
extern "C" {
#endif 

#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <uchar.h>
#include <string.h>
#include <stdbool.h>

#include "stb_image.h"
#include "stb_image_write.h"
#include "stb_truetype.h"

typedef struct
{
    char32_t character;
    unsigned char* bitmap;
    int advance_width;
    int left_side_bearing;
    int bbx_width;
    int bbx_height;
    int xoff;
    int yoff;
} rasterized_character;

typedef struct
{
    int            text_length;
    char32_t*      text;
    int            canvas_width;
    int            canvas_height;
    unsigned char* canvas;
} rasterized_text;

// this function has 2 working modes:
//    - if the out->canvas is NULL, only dimensions & text length required are calculated and written to out argument
//    - otherwise a signle channel bitmap is rendered and written to out argument. 
//    aim for this design is to make memoery allocations visible to user of the API and provide an opportunity for  custom memory allocators
void rasterize_text(const stbtt_fontinfo* font, const float scale, const char32_t* text, rasterized_text* out);

// puts the rendered text on to img at position x & y, single channel imgs are ovewritten however for 3 channel images
// alpha blending is used 
void overlay_text_to_image(rasterized_text* text, int x, int y, unsigned char* img, int img_w, int img_h, int img_c, int rgb);

void init_rasterized_character(const stbtt_fontinfo* font, const char32_t c, const float scale, bool render_bitmap, rasterized_character* out);

#ifdef __cplusplus
}
#endif

#endif