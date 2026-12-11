#include <stdio.h>
#include <stdint.h>
#include <uchar.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_TRUETYPE_IMPLEMENTATION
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
                        if (0 < dst_canvas_x < out->canvas_width &&
                                0 < dst_canvas_y < out->canvas_height)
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
                    // printf("pxl: %x\n", text->canvas[dst_txt]);
                    int dst_img_x = column + x;
                    int dst_img_y = row    + y;

                    if (0 <= dst_img_x && dst_img_x < img_w && 0 <= dst_img_y && dst_img_y < img_h)
                    {
                        int dst_img   = (dst_img_x + dst_img_y * img_w) * img_c;
                        //printf("dst_img: %d\n", dst_img);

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

int main(int argc, char* argv[])
{
    FILE* font_file = fopen("Robot.ttf", "rb");
    if (!font_file) {
        printf("failed to load font file!\n");
        exit(1);
    }

    fseek(font_file, 0L, SEEK_END);
    long int font_file_size = ftell(font_file);
    rewind(font_file);

    printf("file size: %ld\n", font_file_size);

    unsigned char* font_file_content = malloc(font_file_size);
    fread(font_file_content, 1, font_file_size, font_file);
    fclose(font_file);
    
    printf("initializing font...\n");
    stbtt_fontinfo font;

    if (!stbtt_InitFont(&font, font_file_content, 0)) {
        printf("Failed to initialize font!\n");
        free(font_file_content);
        return 1;
    }
    printf("post init font...\n");
    printf("loaded %d glyphs.\n", font.numGlyphs);

    float scale = stbtt_ScaleForPixelHeight(&font, 48);

    char32_t * txt = U"Türkun\nFurkan\nOdluyurt!\nüçşğĞŞŞÜÜÜÜÜÜÜÜÜÜÜÜÖ";
    rasterized_text rt = { 0 };
    rasterize_text(&font, scale, txt, &rt);

    printf("rt.width:  %d\n", rt.canvas_width);
    printf("rt.height: %d\n", rt.canvas_height);

    rt.canvas = (unsigned char*) calloc(rt.canvas_width * rt.canvas_height, sizeof(unsigned char));
    rt.text   = (char32_t*)      calloc(rt.text_length, sizeof(char32_t));

    rasterize_text(&font, scale, txt, &rt);

    char* out_file_name = "rt.png";
    stbi_write_png(out_file_name, rt.canvas_width, rt.canvas_height, 1, rt.canvas, 0);

    int img_w = 600;
    int img_h = 400;
    int img_c = 1;
    unsigned char* img = (unsigned char*) calloc(img_c * img_h * img_w, sizeof(unsigned char));
    
    overlay_text_to_image(&rt, 60, 10, img, img_w, img_h, img_c, 0);
    out_file_name = "overlay.png";
    stbi_write_png(out_file_name, img_w, img_h, img_c, img, 0);

    int img_3c = 3;
    unsigned char* img_3channel = (unsigned char*) calloc(img_3c * img_h * img_w, sizeof(unsigned char));
    
    overlay_text_to_image(&rt, 60, 10, img_3channel, img_w, img_h, img_3c, 0x00DBFF);
    out_file_name = "overlay_3channel.png";
    stbi_write_png(out_file_name, img_w, img_h, img_3c, img_3channel, 0);

    int w, h, c;
    unsigned char* file_content = stbi_load("test.jpg", &w, &h, &c, 0);
    overlay_text_to_image(&rt, 60, 10, file_content, w, h, c, 0x00DBFF);
    out_file_name = "overlay_test.png";
    stbi_write_png(out_file_name, w, h, c, file_content, 0);

    free(img);
    free(img_3channel);
    free(rt.canvas);
    free(rt.text);
    free(font_file_content);  
    stbi_image_free(file_content);  
    return 0;
}
