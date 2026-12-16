#include "gfx/shader.hpp"

#include <SDL.h>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <glm/gtc/type_ptr.hpp>
#include <vector>

namespace fs = std::filesystem;

Shader::~Shader() {
    destroy();
}

Shader::Shader(Shader&& other) noexcept
    : m_program(other.m_program)
    , m_uniformCache(std::move(other.m_uniformCache)) {
    other.m_program = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        destroy();
        m_program = other.m_program;
        m_uniformCache = std::move(other.m_uniformCache);
        other.m_program = 0;
    }
    return *this;
}

void Shader::destroy() {
    if (m_program != 0) {
        gl::DeleteProgram(m_program);
        m_program = 0;
    }
    m_uniformCache.clear();
}

std::string Shader::resolve_asset_path(const std::string& relPath) {
#ifdef __ANDROID__
    // On Android, SDL_RWFromFile reads directly from APK assets/ without prefix.
    return relPath;
#else
    std::vector<fs::path> candidates;
    candidates.emplace_back(relPath);
    candidates.emplace_back(fs::path("assets") / relPath);
    candidates.emplace_back(fs::path("..") / "assets" / relPath);

    if (char* basePath = SDL_GetBasePath()) {
        candidates.emplace_back(fs::path(basePath) / "assets" / relPath);
        SDL_free(basePath);
    }

#ifdef GAME_SOURCE_ASSETS_DIR
    candidates.emplace_back(fs::path(GAME_SOURCE_ASSETS_DIR) / relPath);
#endif

    for (const auto& p : candidates) {
        std::error_code ec;
        if (fs::exists(p, ec)) {
            return p.string();
        }
    }
    return relPath;
#endif
}

bool Shader::read_text_file(const std::string& path, std::string& outText) {
    SDL_RWops* rw = SDL_RWFromFile(path.c_str(), "rb");
    if (!rw) {
        return false;
    }

    const Sint64 size = SDL_RWsize(rw);
    if (size < 0) {
        // Fallback chunked read if size is unknown
        std::string buf;
        char chunk[4096];
        size_t readBytes = 0;
        while ((readBytes = SDL_RWread(rw, chunk, 1, sizeof(chunk))) > 0) {
            buf.append(chunk, readBytes);
        }
        SDL_RWclose(rw);
        outText = std::move(buf);
        return !outText.empty();
    }

    std::string buf(static_cast<size_t>(size), '\0');
    size_t totalRead = 0;
    while (totalRead < static_cast<size_t>(size)) {
        const size_t n = SDL_RWread(rw, buf.data() + totalRead, 1, static_cast<size_t>(size) - totalRead);
        if (n == 0) break;
        totalRead += n;
    }
    SDL_RWclose(rw);
    buf.resize(totalRead);
    outText = std::move(buf);
    return totalRead == static_cast<size_t>(size);
}

GLuint Shader::compile_stage(GLenum stage, const std::string& source, const char* label) {
    const GLuint shader = gl::CreateShader(stage);
    const char* srcPtr = source.c_str();
    gl::ShaderSource(shader, 1, &srcPtr, nullptr);
    gl::CompileShader(shader);

    GLint ok = GL_FALSE;
    gl::GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == GL_FALSE) {
        GLint logLen = 0;
        gl::GetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
        std::string log(static_cast<size_t>(std::max(logLen, 1)), '\0');
        gl::GetShaderInfoLog(shader, logLen, nullptr, log.data());
        std::fprintf(stderr, "[Shader] Compile error (%s):\n%s\n", label, log.c_str());
        gl::DeleteShader(shader);
        return 0;
    }
    return shader;
}

bool Shader::load_from_files(const std::string& vertRelPath,
                             const std::string& fragRelPath,
                             bool isGles) {
    destroy();

    const std::string vertPath = resolve_asset_path(vertRelPath);
    const std::string fragPath = resolve_asset_path(fragRelPath);

    std::string vertBody;
    std::string fragBody;
    if (!read_text_file(vertPath, vertBody)) {
        std::fprintf(stderr, "[Shader] Could not read vertex shader: %s\n", vertPath.c_str());
        return false;
    }
    if (!read_text_file(fragPath, fragBody)) {
        std::fprintf(stderr, "[Shader] Could not read fragment shader: %s\n", fragPath.c_str());
        return false;
    }

    const std::string vertHeader = isGles
        ? "#version 300 es\nprecision highp float;\n"
        : "#version 330 core\n";
    const std::string fragHeader = isGles
        ? "#version 300 es\nprecision mediump float;\n"
        : "#version 330 core\n";

    const GLuint vs = compile_stage(GL_VERTEX_SHADER, vertHeader + vertBody, vertPath.c_str());
    if (vs == 0) return false;

    const GLuint fs = compile_stage(GL_FRAGMENT_SHADER, fragHeader + fragBody, fragPath.c_str());
    if (fs == 0) {
        gl::DeleteShader(vs);
        return false;
    }

    m_program = gl::CreateProgram();
    gl::AttachShader(m_program, vs);
    gl::AttachShader(m_program, fs);
    gl::LinkProgram(m_program);

    gl::DeleteShader(vs);
    gl::DeleteShader(fs);

    GLint linked = GL_FALSE;
    gl::GetProgramiv(m_program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        GLint logLen = 0;
        gl::GetProgramiv(m_program, GL_INFO_LOG_LENGTH, &logLen);
        std::string log(static_cast<size_t>(std::max(logLen, 1)), '\0');
        gl::GetProgramInfoLog(m_program, logLen, nullptr, log.data());
        std::fprintf(stderr, "[Shader] Link error:\n%s\n", log.c_str());
        destroy();
        return false;
    }

    return true;
}

void Shader::use() const {
    gl::UseProgram(m_program);
}

GLint Shader::uniform_location(const char* name) {
    auto it = m_uniformCache.find(name);
    if (it != m_uniformCache.end()) {
        return it->second;
    }
    const GLint loc = gl::GetUniformLocation(m_program, name);
    m_uniformCache.emplace(name, loc);
    return loc;
}

void Shader::set_int(const char* name, int value) {
    gl::Uniform1i(uniform_location(name), value);
}

void Shader::set_float(const char* name, float value) {
    gl::Uniform1f(uniform_location(name), value);
}

void Shader::set_vec2(const char* name, const glm::vec2& v) {
    gl::Uniform2f(uniform_location(name), v.x, v.y);
}

void Shader::set_vec3(const char* name, const glm::vec3& v) {
    gl::Uniform3f(uniform_location(name), v.x, v.y, v.z);
}

void Shader::set_vec4(const char* name, const glm::vec4& v) {
    gl::Uniform4f(uniform_location(name), v.x, v.y, v.z, v.w);
}

void Shader::set_mat4(const char* name, const glm::mat4& m) {
    gl::UniformMatrix4fv(uniform_location(name), 1, GL_FALSE, glm::value_ptr(m));
}
