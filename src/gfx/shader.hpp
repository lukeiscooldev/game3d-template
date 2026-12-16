#pragma once

#include "core/gl_api.hpp"
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <string>
#include <unordered_map>

/// Compiles, links, and binds GLSL vertex/fragment shader programs.
class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    bool load_from_files(const std::string& vertRelPath,
                         const std::string& fragRelPath,
                         bool isGles);
    void destroy();

    void use() const;

    void set_int(const char* name, int value);
    void set_float(const char* name, float value);
    void set_vec2(const char* name, const glm::vec2& v);
    void set_vec3(const char* name, const glm::vec3& v);
    void set_vec4(const char* name, const glm::vec4& v);
    void set_mat4(const char* name, const glm::mat4& m);

    GLuint id() const { return m_program; }

private:
    GLint uniform_location(const char* name);
    static std::string resolve_asset_path(const std::string& relPath);
    static bool read_text_file(const std::string& path, std::string& outText);
    static GLuint compile_stage(GLenum stage, const std::string& source, const char* label);

    GLuint m_program = 0;
    std::unordered_map<std::string, GLint> m_uniformCache;
};
