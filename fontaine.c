#include <stdio.h>
#include <stdint.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

stbtt_fontinfo font;

typedef struct
{
    char character;
    unsigned char* bitmap;
    int ascent;
    int descent;
    int line_gap;
    int advance_width;
    int left_side_bearing;
    int bbx_width;
    int bbx_height;
    int xoff;
    int yoff;
} rasterized_character;

void init_rasterized_character(stbtt_fontinfo* font, char c, float scale, rasterized_character* out)
{
    if (!out || !font)    return;

    out->character = c;
    stbtt_GetFontVMetrics(font, &out->ascent, &out->descent, &out->line_gap);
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

void write_text(char* text, int text_length)
{
    float scale = stbtt_ScaleForPixelHeight(&font, 24);

    int canvas_width   = 200;
    int canvas_height  = 40;
    int canvas_channel = 1;

    unsigned char* canvas = (unsigned char*) calloc(canvas_height * canvas_width, sizeof(unsigned char));

    int x_offset_acc = 0;

    int ascent, descent, line_gap;
    stbtt_GetFontVMetrics(&font, &ascent, &descent, &line_gap);
    
    for (int i = 0; i < text_length; i++)
    {
        rasterized_character rc = { 0 };
        init_rasterized_character(&font, text[i], scale, &rc);

        int x_offset = x_offset_acc;
        int y_offset = scale * rc.ascent;
        
        x_offset += rc.xoff;
        y_offset += rc.yoff;

        for (int row = 0; row < rc.bbx_height; row++)
        {
            for (int col = 0; col < rc.bbx_width; col++)
            {
                canvas[x_offset + col  + (y_offset + row) * canvas_width] = rc.bitmap[col + row * rc.bbx_width];
            }
        }

        x_offset_acc += rc.advance_width * scale;

        if ((i+1) < text_length)
        {
            int kern = stbtt_GetCodepointKernAdvance(
                &font,
                text[i],
                text[i + 1]
            );
            x_offset_acc += kern * scale;
        }
    }

    char* out_file_name = "text.png";
    stbi_write_png(out_file_name, canvas_width, canvas_height, canvas_channel, canvas, 0);

    free(canvas);
}

int main(int argc, char* argv[])
{
    FILE* font_file = fopen("DejaVuSans.ttf", "rb");
    if (!font_file)
    {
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
    if (!stbtt_InitFont(&font, font_file_content, 0))
    {
        printf("Failed to initialize font!\n");
        free(font_file_content);
        return 1;
    }
    printf("post init font...\n");
    printf("loaded %d glyphs.", font.numGlyphs);

    float scale = stbtt_ScaleForPixelHeight(&font, 48);

    char* txt = "Hello World!g";
    write_text(txt, strlen(txt));
    
    free(font_file_content);    
    return 0;
}
