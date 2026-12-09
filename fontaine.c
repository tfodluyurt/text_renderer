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

void write_text(char* text)
{
    float scale = stbtt_ScaleForPixelHeight(&font, 24);
    int canvas_width   = 200;
    int canvas_height  = 40;
    int canvas_channel = 1;
    unsigned char* canvas = (unsigned char*) malloc(sizeof(unsigned char) * canvas_channel * canvas_height * canvas_width);
    canvas = memset(canvas, 0, sizeof(unsigned char) * canvas_channel * canvas_height * canvas_width);

    int x_offset = 0;
    int y_offset = 0;

    
    for (int i = 0; i < strlen(text); i++)
    {
        rasterized_character rc = { 0 };
        init_rasterized_character(&font, text[i], scale, &rc);
        y_offset = scale * rc.ascent;

        printf("char: %c\n", text[i]);
        printf("scale: %f\n", scale);
        printf("ascent: %d\n", rc.ascent);
        printf("descent: %d\n", rc.descent);
        printf("line_gap: %d\n", rc.line_gap);
        printf("advance_width: %d\n", rc.advance_width);
        printf("left_side_bearing: %d\n", rc.left_side_bearing);
        printf("bbx_width: %d\n", rc.bbx_width);
        printf("bbx_height: %d\n", rc.bbx_height);
        printf("xoff: %d\n", rc.xoff);
        printf("yoff: %d\n", rc.yoff);
        printf("y_offset: %d\n", y_offset);
        
        printf("\n");
        for (int row = 0; row < rc.bbx_height; row++)
        {
            for (int column = 0; column < rc.bbx_width; column++)
            printf("%*d ", 5, rc.bitmap[column + row * rc.bbx_width]);
            
            printf("\n");
        }
        
        
        x_offset += rc.left_side_bearing * scale; 

        for (int r = 0; r < rc.bbx_height; r++)
        {
            int cv_r = y_offset      - r + rc.yoff + rc.bbx_height;
            int bm_r = rc.bbx_height - r - 1; 
            memcpy(&canvas[x_offset + cv_r * canvas_width] , &rc.bitmap[bm_r * rc.bbx_width], rc.bbx_width);
        }

        x_offset += rc.advance_width * scale;

        if ((i+1) < strlen(text))
        {
            int kern = stbtt_GetCodepointKernAdvance(
                &font,
                text[i],
                text[i + 1]
            );
            x_offset += kern * scale;
        }

        printf("-----\n");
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

    write_text("Hello World!g");
    
    free(font_file_content);    
    return 0;
}
