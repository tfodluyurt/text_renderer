#include "text_renderer.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

unsigned char* load_font(stbtt_fontinfo* font, const char* font_file_name);

// example 1, basic rendering of Unicode text to bitmap
void test_unicode_text_render(stbtt_fontinfo* font, char32_t* text);

// example 2, place text on a greyscale image
void test_overlay_text_on_grayscale_image(stbtt_fontinfo* font, char32_t* text);

// example 3, read a colored jpeg image and place rendered text with alpha blending
void test_overlay_text_on_image(stbtt_fontinfo* font, char32_t* text, const char* image_file_name);

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        printf("Usage: example <font-file>\n");
        exit(1);
    }

    stbtt_fontinfo font;
    unsigned char* font_file_content = load_font(&font, argv[1]);

    char32_t* txt = U"türkün";
    test_unicode_text_render(&font, txt);
    
    txt = U"Lorem ipsum dolor sit amet,\nconsectetur adipiscing elit.";
    test_overlay_text_on_grayscale_image(&font, txt);
    
    test_overlay_text_on_image(&font, txt, "assets/test.jpg");
 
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

void test_unicode_text_render(stbtt_fontinfo* font, char32_t* text)
{
    // rasterize_text is 2 step function! if canvas is NULL in the out argument
    // function calculates the required width & height and returns without rendering any bitmap.
    // The reason is by calculating required memory beforehand, one can suplly custom allocators
    float scale = stbtt_ScaleForPixelHeight(font, 30);
    
    rasterized_text rendered_text = { 0 };

    rasterize_text(font, scale, text, &rendered_text);
    rendered_text.canvas = (unsigned char*) calloc(rendered_text.canvas_width * rendered_text.canvas_height, sizeof(unsigned char));
    rendered_text.text   = (char32_t*)      calloc(rendered_text.text_length, sizeof(char32_t));
    rasterize_text(font, scale, text, &rendered_text);

    char* out_file_name = "out/rendered_text.png";
    stbi_write_png(out_file_name, rendered_text.canvas_width, rendered_text.canvas_height, 1, rendered_text.canvas, 0);

    free(rendered_text.canvas);
    free(rendered_text.text);
}

void test_overlay_text_on_grayscale_image(stbtt_fontinfo* font, char32_t* text)
{
    float scale = stbtt_ScaleForPixelHeight(font, 30);
    
    rasterized_text rendered_text = { 0 };

    rasterize_text(font, scale, text, &rendered_text);
    rendered_text.canvas = (unsigned char*) calloc(rendered_text.canvas_width * rendered_text.canvas_height, sizeof(unsigned char));
    rendered_text.text   = (char32_t*)      calloc(rendered_text.text_length, sizeof(char32_t));
    rasterize_text(font, scale, text, &rendered_text);

    int img_w = 700;
    int img_h = 200;
    int img_c = 1;
    unsigned char* img = (unsigned char*) calloc(img_c * img_h * img_w, sizeof(unsigned char));
    
    overlay_text_to_image(
        &rendered_text, (img_w - rendered_text.canvas_width)/ 2, (img_h - rendered_text.canvas_height)/ 2,      // text and  X,Y coordinates to place the text
        img, img_w, img_h, img_c,                                                                               // base image and its' dimensions
        0                                                                                                       // pizel color but not used for single channel images
    );
    char* out_file_name = "out/overlay_greyscale.png";
    stbi_write_png(out_file_name, img_w, img_h, img_c, img, 0);

    free(img);
    free(rendered_text.canvas);
    free(rendered_text.text);
}

void test_overlay_text_on_image(stbtt_fontinfo* font, char32_t* text, const char* image_file_name)
{
    float scale = stbtt_ScaleForPixelHeight(font, 30);
    
    rasterized_text rendered_text = { 0 };

    rasterize_text(font, scale, text, &rendered_text);
    rendered_text.canvas = (unsigned char*) calloc(rendered_text.canvas_width * rendered_text.canvas_height, sizeof(unsigned char));
    rendered_text.text   = (char32_t*)      calloc(rendered_text.text_length, sizeof(char32_t));
    rasterize_text(font, scale, text, &rendered_text);

    int w, h, c;
    unsigned char* file_content = stbi_load("assets/test.jpg", &w, &h, &c, 0);
    overlay_text_to_image(
        &rendered_text, 100, 520,   // text and  X,Y coordinates to place the text
        file_content, w, h, c,      // base image and its' dimensions
        0x00DBFF                    // pizel color of the text
    );
    char* out_file_name = "out/overlay_colored.png";
    stbi_write_png(out_file_name, w, h, c, file_content, 0);

    free(rendered_text.canvas);
    free(rendered_text.text);
    stbi_image_free(file_content); 
}