#ifndef TEXT_RENDERER_H
#define TEXT_RENDERER_H

#include <stdio.h>
#include <stdint.h>
#include <uchar.h>
#include <string.h>

#include "stb_image.h"
#include "stb_image_write.h"
#include "stb_truetype.h"

typedef struct
{
    char character;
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

void init_rasterized_character(const stbtt_fontinfo* font, const char32_t c, const float scale, rasterized_character* out)
{
    if (!out || !font)    return;

    out->character = c;
    stbtt_GetCodepointHMetrics(font, c, &out->advance_width, &out->left_side_bearing);

    out->bitmap = stbtt_GetCodepointBitmap(
        font,
        scale,
        scale,
        c,
        &out->bbx_width,
        &out->bbx_height,
        &out->xoff,
        &out->yoff
    );
}

void rasterize_text(const stbtt_fontinfo* font, const float scale, const char32_t* text, rasterized_text* out)
{
    if (!out)   return;

    // measure canvas dimensions
    int   max_x_offset = 0;
    float x_offset_acc = 0;
    int   line_count   = 1;

    int ascent, descent, line_gap;
    stbtt_GetFontVMetrics(font, &ascent, &descent, &line_gap);
    
    out->text_length = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        //printf("c: %d\n", text[i]);

        if (text[i] == '\0')
            break;
        
        out->text_length++;
        if (text[i] == '\n') {
            line_count++;
            if (x_offset_acc > max_x_offset)
                max_x_offset = (int)x_offset_acc;

            x_offset_acc = 0;
        }
        else {
            rasterized_character rc = { 0 };
            init_rasterized_character(font, text[i], scale, &rc);

            int x_offset = x_offset_acc;
            x_offset += rc.xoff;

            int y_offset = (line_count -1 ) * scale * (ascent - descent + line_gap);
            y_offset += scale * ascent;
            y_offset += rc.yoff;
            
            for (int row = 0; row < rc.bbx_height; row++) {
                for (int col = 0; col < rc.bbx_width; col++) {
                    int dst_canvas_x = x_offset + col;
                    int dst_canvas_y = (y_offset + row) * out->canvas_width;
                    int dst_canvas   = dst_canvas_x + dst_canvas_y;
                    int dst_bitmap   = col + row * rc.bbx_width;

                    if (out->canvas)
                        if (0 < dst_canvas_x && dst_canvas_x < out->canvas_width &&
                                0 < dst_canvas_y && dst_canvas_y < out->canvas_height)
                            out->canvas[dst_canvas] = rc.bitmap[dst_bitmap];
                }
            }
            
            x_offset_acc += rc.advance_width * scale;
            
            if (text[i+1] != '\0') {
                int kern = stbtt_GetCodepointKernAdvance(
                    font,
                    text[i],
                    text[i + 1]
                );
                x_offset_acc += kern * scale;
            }
        }

        if (x_offset_acc > max_x_offset)
            max_x_offset = (int)x_offset_acc;

        //printf("x_offset:     %d\n", x_offset);
        //printf("x_offset_acc: %d\n", x_offset_acc);
        //printf("max_x_offset: %d\n", max_x_offset);
        //printf("y_offset:     %d\n", y_offset);
    }

    
    
    //printf("loop completed\n");
    out->canvas_width  = max_x_offset;
    out->canvas_height = line_count * scale * (ascent - descent + line_gap);
    wcscpy_s((wchar_t*)out->text, out->text_length, (wchar_t*)text);
}

void overlay_text_to_image(rasterized_text* text, int x, int y, unsigned char* img, int img_w, int img_h, int img_c, int rgb)
{
    for (int row = 0; row < text->canvas_height; row++) 
    {
        for (int column = 0; column < text->canvas_width; column++) 
        {
            int dst_txt_x = column;
            int dst_txt_y = row;

            if (0 <= dst_txt_x && dst_txt_x < text->canvas_width && 0 <= dst_txt_y && dst_txt_y < text->canvas_height) 
            {
                int dst_txt = dst_txt_x + dst_txt_y * text->canvas_width;
                if (text->canvas[dst_txt] != 0) 
                {
                    int dst_img_x = column + x;
                    int dst_img_y = row    + y;

                    if (0 <= dst_img_x && dst_img_x < img_w && 0 <= dst_img_y && dst_img_y < img_h)
                    {
                        int dst_img   = (dst_img_x + dst_img_y * img_w) * img_c;

                        if (img_c == 1)
                            img[dst_img] = text->canvas[dst_txt];
                        else if (img_c > 2)
                        {
                            unsigned char alpha = text->canvas[dst_txt];

                            img[dst_img]     = ((alpha * ((rgb >> 16) & 0xFF)) + (255 - alpha) * img[dst_img])     / 255;
                            img[dst_img + 1] = ((alpha * ((rgb >> 8 ) & 0xFF)) + (255 - alpha) * img[dst_img + 1]) / 255;
                            img[dst_img + 2] = ((alpha * ( rgb        & 0xFF)) + (255 - alpha) * img[dst_img + 2]) / 255;
                        }
                    }
                }
            }
        }
    }
}

void copy_ROI(unsigned char* src, int src_w, int src_h, int src_c, int roi_x, int roi_y, int roi_w, int roi_h)
{
    unsigned char* roi = (unsigned char*) malloc(sizeof(unsigned char) * roi_w * roi_h * src_c);

    for (int row = 0; row < roi_h; row++)
    {
        memcpy(&roi[row * roi_w * src_c], &src[(roi_y + row) * src_w * src_c + roi_x * src_c], sizeof(unsigned char) * roi_w * src_c);
    }

    stbi_write_jpg("roi.jpg", roi_w, roi_h, src_c, roi, 90);
    free(roi);
}


#endif