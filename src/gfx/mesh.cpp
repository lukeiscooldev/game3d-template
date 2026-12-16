#include "gfx/mesh.hpp"

#include <cstddef>
#include <glm/geometric.hpp>

Mesh::~Mesh() {
    destroy();
}

Mesh::Mesh(Mesh&& other) noexcept
    : m_vao(other.m_vao)
    , m_vbo(other.m_vbo)
    , m_ebo(other.m_ebo)
    , m_indexCount(other.m_indexCount) {
    other.m_vao = 0;
    other.m_vbo = 0;
    other.m_ebo = 0;
    other.m_indexCount = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        destroy();
        m_vao = other.m_vao;
        m_vbo = other.m_vbo;
        m_ebo = other.m_ebo;
        m_indexCount = other.m_indexCount;
        other.m_vao = 0;
        other.m_vbo = 0;
        other.m_ebo = 0;
        other.m_indexCount = 0;
    }
    return *this;
}

void Mesh::destroy() {
    if (m_ebo != 0) {
        gl::DeleteBuffers(1, &m_ebo);
        m_ebo = 0;
    }
    if (m_vbo != 0) {
        gl::DeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_vao != 0) {
        gl::DeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    m_indexCount = 0;
}

void Mesh::create(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices) {
    destroy();

    gl::GenVertexArrays(1, &m_vao);
    gl::GenBuffers(1, &m_vbo);
    gl::GenBuffers(1, &m_ebo);

    gl::BindVertexArray(m_vao);

    gl::BindBuffer(GL_ARRAY_BUFFER, m_vbo);
    gl::BufferData(GL_ARRAY_BUFFER,
                   static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                   vertices.data(),
                   GL_STATIC_DRAW);

    gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    gl::BufferData(GL_ELEMENT_ARRAY_BUFFER,
                   static_cast<GLsizeiptr>(indices.size() * sizeof(uint32_t)),
                   indices.data(),
                   GL_STATIC_DRAW);

    gl::EnableVertexAttribArray(0);
    gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            reinterpret_cast<const void*>(offsetof(Vertex, pos)));

    gl::EnableVertexAttribArray(1);
    gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            reinterpret_cast<const void*>(offsetof(Vertex, normal)));

    gl::EnableVertexAttribArray(2);
    gl::VertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            reinterpret_cast<const void*>(offsetof(Vertex, uv)));

    gl::BindVertexArray(0);
    m_indexCount = static_cast<GLsizei>(indices.size());
}

void Mesh::draw() const {
    if (m_vao == 0 || m_indexCount == 0) return;
    gl::BindVertexArray(m_vao);
    gl::DrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
}

Mesh Mesh::create_box(float sx, float sy, float sz) {
    const float hx = sx * 0.5f;
    const float hy = sy * 0.5f;
    const float hz = sz * 0.5f;

    std::vector<Vertex> v;
    std::vector<uint32_t> idx;
    v.reserve(24);
    idx.reserve(36);

    auto add_face = [&](glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 n) {
        const uint32_t base = static_cast<uint32_t>(v.size());
        v.push_back({p0, n, {0.0f, 0.0f}});
        v.push_back({p1, n, {1.0f, 0.0f}});
        v.push_back({p2, n, {1.0f, 1.0f}});
        v.push_back({p3, n, {0.0f, 1.0f}});
        idx.push_back(base + 0);
        idx.push_back(base + 1);
        idx.push_back(base + 2);
        idx.push_back(base + 0);
        idx.push_back(base + 2);
        idx.push_back(base + 3);
    };

    // +Z (Front)
    add_face({-hx, -hy, hz}, {hx, -hy, hz}, {hx, hy, hz}, {-hx, hy, hz}, {0, 0, 1});
    // -Z (Back)
    add_face({hx, -hy, -hz}, {-hx, -hy, -hz}, {-hx, hy, -hz}, {hx, hy, -hz}, {0, 0, -1});
    // +X (Right)
    add_face({hx, -hy, hz}, {hx, -hy, -hz}, {hx, hy, -hz}, {hx, hy, hz}, {1, 0, 0});
    // -X (Left)
    add_face({-hx, -hy, -hz}, {-hx, -hy, hz}, {-hx, hy, hz}, {-hx, hy, -hz}, {-1, 0, 0});
    // +Y (Top)
    add_face({-hx, hy, hz}, {hx, hy, hz}, {hx, hy, -hz}, {-hx, hy, -hz}, {0, 1, 0});
    // -Y (Bottom)
    add_face({-hx, -hy, -hz}, {hx, -hy, -hz}, {hx, -hy, hz}, {-hx, -hy, hz}, {0, -1, 0});

    Mesh m;
    m.create(v, idx);
    return m;
}

Mesh Mesh::create_plane(float width, float depth) {
    const float hx = width * 0.5f;
    const float hz = depth * 0.5f;

    const std::vector<Vertex> v = {
        {{-hx, 0.0f, hz},  {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
        {{hx,  0.0f, hz},  {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
        {{hx,  0.0f, -hz}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}},
        {{-hx, 0.0f, -hz}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}},
    };
    const std::vector<uint32_t> idx = {0, 1, 2, 0, 2, 3};

    Mesh m;
    m.create(v, idx);
    return m;
}

Mesh Mesh::create_octahedron(float r) {
    const glm::vec3 top(0.0f, r * 1.25f, 0.0f);
    const glm::vec3 bot(0.0f, -r * 1.25f, 0.0f);
    const glm::vec3 px(r, 0.0f, 0.0f);
    const glm::vec3 nx(-r, 0.0f, 0.0f);
    const glm::vec3 pz(0.0f, 0.0f, r);
    const glm::vec3 nz(0.0f, 0.0f, -r);

    std::vector<Vertex> v;
    std::vector<uint32_t> idx;

    auto add_tri = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c) {
        const glm::vec3 n = glm::normalize(glm::cross(b - a, c - a));
        const uint32_t base = static_cast<uint32_t>(v.size());
        v.push_back({a, n, {0.0f, 0.0f}});
        v.push_back({b, n, {1.0f, 0.0f}});
        v.push_back({c, n, {0.5f, 1.0f}});
        idx.push_back(base);
        idx.push_back(base + 1);
        idx.push_back(base + 2);
    };

    // Upper pyramid
    add_tri(pz, px, top);
    add_tri(px, nz, top);
    add_tri(nz, nx, top);
    add_tri(nx, pz, top);
    // Lower pyramid
    add_tri(px, pz, bot);
    add_tri(nz, px, bot);
    add_tri(nx, nz, bot);
    add_tri(pz, nx, bot);

    Mesh m;
    m.create(v, idx);
    return m;
}
