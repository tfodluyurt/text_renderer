#include "text_renderer.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        printf("Usage: example <font-file>\n");
        exit(1);
    }
    FILE* font_file = fopen(argv[1], "rb");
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
    unsigned char* file_content = stbi_load("assets/test.jpg", &w, &h, &c, 0);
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
