// Nioro Motor Grap - Texturas en la GPU.
#pragma once

#include "nioro/render/GL.h"
#include "nioro/render/Image.h"

namespace nioro {

class Texture {
public:
    Texture() = default;
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // pixelArt = true: sin suavizado (pixeles nitidos al ampliar).
    bool create(const Image& img, bool pixelArt);
    void bind(int unit) const;

    GLuint id() const { return id_; }
    int width() const { return width_; }
    int height() const { return height_; }
    bool hasAlpha() const { return hasAlpha_; }

private:
    GLuint id_ = 0;
    int width_ = 0, height_ = 0;
    bool hasAlpha_ = false;
};

}  // namespace nioro
