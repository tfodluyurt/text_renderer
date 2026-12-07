#include <stdio.h>
#include <stdint.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

void copy_ROI(unsigned char* src, int src_w, int src_h, int src_c, int roi_x, int roi_y, int roi_w, int roi_h);
void divide_img_to_channels(unsigned char* src, int w, int h, int c);

int main(int argc, char* argv[])
{
    int w, h, c;
    
    unsigned char* file_content = stbi_load(argv[1], &w, &h, &c, 0);
    if (!file_content)
    {
        printf("file load has failed!\n");
        exit(1);
    }

    printf("w: %d, h: %d, c: %d\n", w, h, c);

    divide_img_to_channels(file_content, w, h, c);

    copy_ROI(file_content, w, h, c, 140, 150, 100, 70);

    stbi_image_free(file_content);
    return 0;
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

void divide_img_to_channels(unsigned char* src, int w, int h, int c)
{
    unsigned char** imgs = (unsigned char**) malloc(sizeof(unsigned char*) * c);

    for (int channel = 0; channel < c; channel++)
    {
        imgs[channel] = (unsigned char*) malloc(sizeof(unsigned char) * w * h);
    }

    for (int pxl = 0; pxl < w * h; pxl++)
    {
        for (int channel = 0; channel < c; channel++)
        {
            imgs[channel][pxl] = src[channel + c * pxl];                    
            // printf("channrl: %d, p: %d, src_index: %d\n", channel, column + row * w, channel + c * (column + row * w));
        }
    }

    for (int channel = 0; channel < c; channel++)
    {
        char out_file_name[128] = { 0 };
        snprintf(out_file_name, 128, "out_file_%d.jpg", channel);

        stbi_write_jpg(out_file_name, w, h, 1, imgs[channel], 90);
    }
}