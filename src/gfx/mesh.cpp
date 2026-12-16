#include "gfx/mesh.hpp"

#include <cmath>
#include <cstddef>
#include <glm/geometric.hpp>

namespace {
constexpr float kPi = 3.14159265359f;
constexpr float kTwoPi = 6.28318530718f;
}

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

    add_face({-hx, -hy, hz}, {hx, -hy, hz}, {hx, hy, hz}, {-hx, hy, hz}, {0, 0, 1});
    add_face({hx, -hy, -hz}, {-hx, -hy, -hz}, {-hx, hy, -hz}, {hx, hy, -hz}, {0, 0, -1});
    add_face({hx, -hy, hz}, {hx, -hy, -hz}, {hx, hy, -hz}, {hx, hy, hz}, {1, 0, 0});
    add_face({-hx, -hy, -hz}, {-hx, -hy, hz}, {-hx, hy, hz}, {-hx, hy, -hz}, {-1, 0, 0});
    add_face({-hx, hy, hz}, {hx, hy, hz}, {hx, hy, -hz}, {-hx, hy, -hz}, {0, 1, 0});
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

    add_tri(pz, px, top);
    add_tri(px, nz, top);
    add_tri(nz, nx, top);
    add_tri(nx, pz, top);

    add_tri(px, pz, bot);
    add_tri(nz, px, bot);
    add_tri(nx, nz, bot);
    add_tri(pz, nx, bot);

    Mesh m;
    m.create(v, idx);
    return m;
}

Mesh Mesh::create_wedge(float sx, float sy, float sz) {
    const float hx = sx * 0.5f;
    const float hy = sy * 0.5f;
    const float hz = sz * 0.5f;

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

    auto add_quad = [&](glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3) {
        const glm::vec3 n = glm::normalize(glm::cross(p1 - p0, p2 - p0));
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

    // High back (+Z)
    add_quad({-hx, -hy, hz}, {hx, -hy, hz}, {hx, hy, hz}, {-hx, hy, hz});
    // Bottom (-Y)
    add_quad({-hx, -hy, -hz}, {hx, -hy, -hz}, {hx, -hy, hz}, {-hx, -hy, hz});
    // Sloped ramp top (from z=-hz,y=-hy up to z=+hz,y=+hy)
    add_quad({-hx, -hy, -hz}, {-hx, hy, hz}, {hx, hy, hz}, {hx, -hy, -hz});
    // Right (+X) triangle
    add_tri({hx, -hy, -hz}, {hx, hy, hz}, {hx, -hy, hz});
    // Left (-X) triangle
    add_tri({-hx, -hy, hz}, {-hx, hy, hz}, {-hx, -hy, -hz});

    Mesh m;
    m.create(v, idx);
    return m;
}

Mesh Mesh::create_cylinder(float radius, float height, int segments) {
    const float hy = height * 0.5f;
    std::vector<Vertex> v;
    std::vector<uint32_t> idx;

    // Side quads
    for (int i = 0; i < segments; ++i) {
        const float a0 = (static_cast<float>(i) / segments) * kTwoPi;
        const float a1 = (static_cast<float>(i + 1) / segments) * kTwoPi;
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);

        const uint32_t base = static_cast<uint32_t>(v.size());
        const float u0 = static_cast<float>(i) / segments;
        const float u1 = static_cast<float>(i + 1) / segments;

        v.push_back({{c0 * radius, -hy, s0 * radius}, {c0, 0.0f, s0}, {u0, 0.0f}});
        v.push_back({{c1 * radius, -hy, s1 * radius}, {c1, 0.0f, s1}, {u1, 0.0f}});
        v.push_back({{c1 * radius,  hy, s1 * radius}, {c1, 0.0f, s1}, {u1, 1.0f}});
        v.push_back({{c0 * radius,  hy, s0 * radius}, {c0, 0.0f, s0}, {u0, 1.0f}});

        // Outward CCW when viewed from outside (+X/+Z): (c0,s0)->(c1,s1) goes clockwise in XZ,
        // wait: cos(a),sin(a) increases clockwise in XZ (0=+X, pi/2=+Z). To face outward CCW:
        // (0, 3, 2) and (0, 2, 1)
        idx.push_back(base + 0);
        idx.push_back(base + 3);
        idx.push_back(base + 2);
        idx.push_back(base + 0);
        idx.push_back(base + 2);
        idx.push_back(base + 1);
    }

    // Top & bottom caps
    const uint32_t topCenter = static_cast<uint32_t>(v.size());
    v.push_back({{0.0f, hy, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; ++i) {
        const float a = (static_cast<float>(i) / segments) * kTwoPi;
        const float c = std::cos(a), s = std::sin(a);
        v.push_back({{c * radius, hy, s * radius}, {0.0f, 1.0f, 0.0f}, {0.5f + 0.5f * c, 0.5f + 0.5f * s}});
    }
    for (int i = 0; i < segments; ++i) {
        idx.push_back(topCenter);
        idx.push_back(topCenter + 1 + static_cast<uint32_t>(i + 1));
        idx.push_back(topCenter + 1 + static_cast<uint32_t>(i));
    }

    const uint32_t botCenter = static_cast<uint32_t>(v.size());
    v.push_back({{0.0f, -hy, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; ++i) {
        const float a = (static_cast<float>(i) / segments) * kTwoPi;
        const float c = std::cos(a), s = std::sin(a);
        v.push_back({{c * radius, -hy, s * radius}, {0.0f, -1.0f, 0.0f}, {0.5f + 0.5f * c, 0.5f + 0.5f * s}});
    }
    for (int i = 0; i < segments; ++i) {
        idx.push_back(botCenter);
        idx.push_back(botCenter + 1 + static_cast<uint32_t>(i));
        idx.push_back(botCenter + 1 + static_cast<uint32_t>(i + 1));
    }

    Mesh m;
    m.create(v, idx);
    return m;
}

Mesh Mesh::create_sphere(float radius, int rings, int sectors) {
    std::vector<Vertex> v;
    std::vector<uint32_t> idx;

    for (int r = 0; r <= rings; ++r) {
        const float phi = kPi * static_cast<float>(r) / static_cast<float>(rings);
        const float y = std::cos(phi);
        const float sinPhi = std::sin(phi);

        for (int s = 0; s <= sectors; ++s) {
            const float theta = kTwoPi * static_cast<float>(s) / static_cast<float>(sectors);
            const float x = sinPhi * std::cos(theta);
            const float z = sinPhi * std::sin(theta);

            const glm::vec3 n(x, y, z);
            v.push_back({
                n * radius,
                n,
                {static_cast<float>(s) / sectors, static_cast<float>(r) / rings}
            });
        }
    }

    const int stride = sectors + 1;
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < sectors; ++s) {
            const uint32_t i0 = static_cast<uint32_t>(r * stride + s);
            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = static_cast<uint32_t>((r + 1) * stride + s);
            const uint32_t i3 = i2 + 1;

            idx.push_back(i0);
            idx.push_back(i1);
            idx.push_back(i2);
            idx.push_back(i1);
            idx.push_back(i3);
            idx.push_back(i2);
        }
    }

    Mesh m;
    m.create(v, idx);
    return m;
}
