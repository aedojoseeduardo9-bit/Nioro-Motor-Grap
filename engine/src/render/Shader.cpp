#include "nioro/render/Shader.h"

#include <vector>

#include "nioro/core/Log.h"

namespace nioro {

namespace {
GLuint compileStage(GLenum type, const std::string& original) {
    // Los shaders se escriben en GLSL ES 3.00; en PC se cambia la cabecera a 330 core.
    std::string src = original;
    const std::string es = "#version 300 es";
    if (src.compare(0, es.size(), es) == 0) src = std::string(kGlslVersion) + src.substr(es.size());
    GLuint s = glCreateShader(type);
    const char* c = src.c_str();
    glShaderSource(s, 1, &c, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len > 1 ? len : 1);
        glGetShaderInfoLog(s, len, nullptr, log.data());
        NIORO_ERROR(std::string("Error compilando shader: ") + log.data());
        glDeleteShader(s);
        return 0;
    }
    return s;
}
}  // namespace

Shader::~Shader() {
    if (program_) glDeleteProgram(program_);
}

bool Shader::compile(const std::string& vertexSrc, const std::string& fragmentSrc) {
    GLuint vs = compileStage(GL_VERTEX_SHADER, vertexSrc);
    GLuint fs = compileStage(GL_FRAGMENT_SHADER, fragmentSrc);
    if (!vs || !fs) return false;
    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glBindAttribLocation(program_, 0, "aPosition");
    glBindAttribLocation(program_, 1, "aNormal");
    glBindAttribLocation(program_, 2, "aUV");
    glLinkProgram(program_);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len > 1 ? len : 1);
        glGetProgramInfoLog(program_, len, nullptr, log.data());
        NIORO_ERROR(std::string("Error enlazando shader: ") + log.data());
        glDeleteProgram(program_);
        program_ = 0;
        return false;
    }
    return true;
}

void Shader::use() const { glUseProgram(program_); }

GLint Shader::location(const char* name) {
    auto it = cache_.find(name);
    if (it != cache_.end()) return it->second;
    GLint loc = glGetUniformLocation(program_, name);
    cache_.emplace(name, loc);
    return loc;
}

void Shader::set(const char* name, float v) { glUniform1f(location(name), v); }
void Shader::set(const char* name, int v) { glUniform1i(location(name), v); }
void Shader::set(const char* name, const Vec3& v) { glUniform3f(location(name), v.x, v.y, v.z); }
void Shader::set(const char* name, const Mat4& m) { glUniformMatrix4fv(location(name), 1, GL_FALSE, m.m); }
void Shader::setMat3(const char* name, const Mat4& m) {
    float n[9] = {m.m[0], m.m[1], m.m[2], m.m[4], m.m[5], m.m[6], m.m[8], m.m[9], m.m[10]};
    glUniformMatrix3fv(location(name), 1, GL_FALSE, n);
}

}  // namespace nioro
