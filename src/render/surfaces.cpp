// The photographed surfaces (assets/surfaces, made by art/surfaces.py): asphalt, concrete, brick, marble, stone.
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

#include "render/renderer.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "render/stb_image.h"
#pragma GCC diagnostic pop

struct SurfaceFile {
  const unsigned char *data, *end;
};
extern const SurfaceFile SURFACE_FILES[];
extern const int SURFACE_FILE_N;

// Two stacks of pictures with one layer per material: the colour against its average, and the normal with roughness or mortar.
void Renderer::makeSurfaces() {
  const int N = 1024, L = SURFACE_FILE_N / 2;
  std::vector<unsigned char *> px((size_t)SURFACE_FILE_N, nullptr);
  std::atomic<int> next{0};
  std::vector<std::thread> pool;
  for (int t = 0; t < 4; t++)
    pool.emplace_back([&] {
      for (int i; (i = next++) < SURFACE_FILE_N;) {
        int w = 0, h = 0, c = 0;
        px[(size_t)i] = stbi_load_from_memory(SURFACE_FILES[i].data, (int)(SURFACE_FILES[i].end - SURFACE_FILES[i].data), &w, &h, &c, 4);
        if (px[(size_t)i] && (w != N || h != N)) {
          stbi_image_free(px[(size_t)i]);
          px[(size_t)i] = nullptr;
        }
      }
    });
  for (auto &t : pool) t.join();
  for (int k = 0; k < 2; k++) {
    GLuint &t = k ? surfN : surf;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D_ARRAY, t);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, k ? GL_RGBA8 : GL_SRGB8_ALPHA8, N, N, L, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    for (int i = 0; i < L; i++) {
      unsigned char *p = px[(size_t)(i * 2 + k)];
      if (!p) {
        fprintf(stderr, "surface %d cannot be read\n", i * 2 + k);
        exit(1);
      }
      glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, i, N, N, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
      stbi_image_free(p);
    }
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
  }
}
