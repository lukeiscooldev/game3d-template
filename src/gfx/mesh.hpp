#pragma once

#include "core/gl_api.hpp"
#include <cstdint>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <vector>

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec2 uv;
};

/// Indexed triangle mesh stored in an OpenGL VAO/VBO/EBO.
class Mesh {
public:
    Mesh() = default;
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void create(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);
    void destroy();
    void draw() const;

    static Mesh create_box(float sx = 1.0f, float sy = 1.0f, float sz = 1.0f);
    static Mesh create_plane(float width = 10.0f, float depth = 10.0f);
    static Mesh create_octahedron(float radius = 0.5f);
    /// Unit wedge rising from y=-sy/2 at z=-sz/2 up to y=+sy/2 at z=+sz/2.
    static Mesh create_wedge(float sx = 1.0f, float sy = 1.0f, float sz = 1.0f);
    static Mesh create_cylinder(float radius = 0.5f, float height = 1.0f, int segments = 16);
    static Mesh create_sphere(float radius = 0.5f, int rings = 10, int sectors = 16);

private:
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLsizei m_indexCount = 0;
};
