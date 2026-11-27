#include "nioro/render/Texture.h"

namespace nioro {

Texture::~Texture() {
    if (id_) glDeleteTextures(1, &id_);
}

bool Texture::create(const Image& img, bool pixelArt) {
    if (img.width <= 0 || img.height <= 0) return false;
    width_ = img.width;
    height_ = img.height;
    hasAlpha_ = false;
    for (size_t i = 3; i < img.rgba.size(); i += 4)
        if (img.rgba[i] < 255) { hasAlpha_ = true; break; }
    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_2D, id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width_, height_, 0, GL_RGBA, GL_UNSIGNED_BYTE, img.rgba.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, pixelArt ? GL_NEAREST : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, pixelArt ? GL_NEAREST : GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (!pixelArt) glGenerateMipmap(GL_TEXTURE_2D);
    return true;
}

void Texture::bind(int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, id_);
}

}  // namespace nioro
