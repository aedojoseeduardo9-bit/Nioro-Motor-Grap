// Nioro Motor Grap - Programa de shaders GLSL ES 3.00.
#pragma once

#include <string>
#include <unordered_map>

#include "nioro/core/Math.h"
#include "nioro/render/GL.h"

namespace nioro {

class Shader {
public:
    Shader() = default;
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    bool compile(const std::string& vertexSrc, const std::string& fragmentSrc);
    void use() const;

    void set(const char* name, float v);
    void set(const char* name, int v);
    void set(const char* name, const Vec3& v);
    void set(const char* name, const Mat4& m);
    void setMat3(const char* name, const Mat4& m);  // usa la parte 3x3 superior

    GLuint id() const { return program_; }

private:
    GLint location(const char* name);
    GLuint program_ = 0;
    std::unordered_map<std::string, GLint> cache_;
};

}  // namespace nioro
