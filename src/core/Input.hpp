#pragma once
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <jpeglib.h>
#include <string>
#include <vector>

class InputManager {
public:
  static auto Get() -> InputManager & {
    static InputManager instance;
    return instance;
  }

  void Init() {
    const char *scaleEnv = std::getenv("GTK_SCALE");
    if (scaleEnv) {
      scaleFactor = std::stof(scaleEnv);
    } else {
      scaleFactor = 2.0f; // Default
    }
  }

  [[nodiscard]] auto GetScale() const -> float { return scaleFactor; }

  // Convert raw window coordinates to logical scaled coordinates
  void GetScaledMouse(int rawX, int rawY, float &outX, float &outY) {
    // Since we're dividing the ortho projection by scaleFactor,
    // we also need to divide the mouse coordinates by scaleFactor
    // to get them into the same coordinate space
    outX = (float)rawX / scaleFactor;
    outY = (float)rawY / scaleFactor;
  }

  // Load JPEG texture and return OpenGL texture ID
  static auto LoadJPEGTexture(const std::string &filename) -> GLuint {
    FILE *file = fopen(filename.c_str(), "rb");
    if (!file) {
      std::cerr << "Failed to open texture file: " << filename << '\n';
      return 0;
    }

    struct jpeg_decompress_struct cinfo;
    struct jpeg_error_mgr jerr;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&cinfo);
    jpeg_stdio_src(&cinfo, file);
    jpeg_read_header(&cinfo, TRUE);
    jpeg_start_decompress(&cinfo);

    int width = cinfo.output_width;
    int height = cinfo.output_height;
    int channels = cinfo.output_components;

    std::vector<unsigned char> data(width * height * channels);
    unsigned char *rowPtr;

    while (static_cast<unsigned>(cinfo.output_scanline) <
           static_cast<unsigned>(height)) {
      rowPtr = &data[cinfo.output_scanline * width * channels];
      jpeg_read_scanlines(&cinfo, &rowPtr, 1);
    }

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    fclose(file);

    // Create OpenGL texture
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLenum format = (channels == 3) ? GL_RGB : GL_RGBA;
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
                 GL_UNSIGNED_BYTE, data.data());

    std::cout << "Loaded texture: " << filename << " (" << width << "x"
              << height << ")\n";
    return textureID;
  }

private:
  float scaleFactor = 1.0f;
};
