/* The JPEG and PNG decoders of stb_image 2.34, unchanged from
   https://github.com/nothings/stb (commit 21866938dc82). */
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 4096
#include "stb_image.h"
