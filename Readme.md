# Text Rendering with STB Libraries

text_Rendere.h is based on stb_image.h, stb_image_write.h & stb_trutype.h and has the functionlity to
 - render a unicode string to bitmap
    ---
    ![](out/rendered_text.png)
    ---
   - '\n' is supported as newline
    ---
    ![](out/overlay_greyscale.png)
    ---
 - overlay text bitmap to colorful image
    ---
    ![](out/overlay_colored.png)
    ---
# Build Example

```bash
$ $CC example.c text_renderer.c -lm -o example
$ ./example <font-file>
```