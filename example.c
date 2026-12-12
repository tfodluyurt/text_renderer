#include "text_renderer.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

unsigned char* load_font(stbtt_fontinfo* font, const char* font_file_name);

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        printf("Usage: example <font-file>\n");
        exit(1);
    }

    stbtt_fontinfo font;
    unsigned char* font_file_content = load_font(&font, argv[1]);
    
    // example 1, basic rendering of Unicode text to bitmap
    // rasterize_text is 2 step function! if canvas is NULL in the out argument
    // function calculates the required width & height and returns without rendering any bitmap.
    // The reason is by calculating required memory beforehand, one can suplly custom allocators
    float scale = stbtt_ScaleForPixelHeight(&font, 30);
    char32_t * txt = U"Lorem ipsum dolor sit amet,\nconsectetur adipiscing elit.";
    rasterized_text rendered_text = { 0 };

    rasterize_text(&font, scale, txt, &rendered_text);
    rendered_text.canvas = (unsigned char*) calloc(rendered_text.canvas_width * rendered_text.canvas_height, sizeof(unsigned char));
    rendered_text.text   = (char32_t*)      calloc(rendered_text.text_length, sizeof(char32_t));
    rasterize_text(&font, scale, txt, &rendered_text);

    char* out_file_name = "out/rendered_text.png";
    stbi_write_png(out_file_name, rendered_text.canvas_width, rendered_text.canvas_height, 1, rendered_text.canvas, 0);
    
    // example 2, place text on a greyscale image
    int img_w = 700;
    int img_h = 200;
    int img_c = 1;
    unsigned char* img = (unsigned char*) calloc(img_c * img_h * img_w, sizeof(unsigned char));
    
    overlay_text_to_image(
        &rendered_text, 60, 10,     // text and  X,Y coordinates to place the text
        img, img_w, img_h, img_c,   // base image and its' dimensions
        0                           // pizel color but not used for single channel images
    );
    out_file_name = "out/overlay_greyscale.png";
    stbi_write_png(out_file_name, img_w, img_h, img_c, img, 0);

    // example 3, read a colored jpeg image and place rendered text with alpha blending
    int w, h, c;
    unsigned char* file_content = stbi_load("assets/test.jpg", &w, &h, &c, 0);
    overlay_text_to_image(
        &rendered_text, 100, 520,   // text and  X,Y coordinates to place the text
        file_content, w, h, c,      // base image and its' dimensions
        0x00DBFF                    // pizel color of the text
    );
    out_file_name = "out/overlay_test.png";
    stbi_write_png(out_file_name, w, h, c, file_content, 0);

    // cleanup 
    free(img);
    free(rendered_text.canvas);
    free(rendered_text.text);
    stbi_image_free(file_content);  
    free(font_file_content);  
    return 0;
}

unsigned char* load_font(stbtt_fontinfo* font, const char* font_file_name)
{
    FILE* font_file = fopen(font_file_name, "rb");
    if (!font_file) {
        printf("failed to load font file!\n");
        exit(1);
    }
    
    fseek(font_file, 0L, SEEK_END);
    long int font_file_size = ftell(font_file);
    rewind(font_file);
    
    unsigned char* font_file_content = malloc(font_file_size);
    fread(font_file_content, 1, font_file_size, font_file);
    fclose(font_file);
    
    if (!stbtt_InitFont(font, font_file_content, 0)) {
        printf("Failed to initialize font!\n");
        free(font_file_content);
        exit(1);
    }

    printf("loaded %d glyphs.\n", font->numGlyphs);
    return font_file_content;
}