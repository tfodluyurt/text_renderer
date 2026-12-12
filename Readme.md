# Text Rendering with STB Libraries

text_Rendere.h is based on stb_image.h, stb_image_write.h & stb_trutype.h and has the functionlity to
 - render a unicode string to bitmap

   - '\n' is supported as newline
   - renderer function can return bitmap size required before rendering

 - overlay text bitmap 
    - to greysacele image
    
    - to colorful image

# Build Example

```bash
$ $CC example.c text_renderer.c -o example
$ ./example <font-file>
```