#include "scene/world.hpp"
#include "gfx/shader.hpp"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

void World::init() {
    m_groundPlane = Mesh::create_plane(80.0f, 80.0f);
    m_unitBox = Mesh::create_box(1.0f, 1.0f, 1.0f);
    m_crystalMesh = Mesh::create_octahedron(0.42f);

    m_whiteTex = Texture2D::make_white();
    m_checkerTex = Texture2D::make_checker(128, 4);
    m_gridTex = Texture2D::make_grid_tile(128);
    m_crateTex = Texture2D::make_crate(128);

    m_entities.clear();

    // Ground slab collider (invisible top plane handled by m_groundPlane, collider keeps player at y >= 0)
    // Arena boundary walls (subtle low perimeter curb)
    add_static_box({0.0f, 0.75f, -32.0f}, {64.0f, 1.5f, 1.0f}, {0.42f, 0.46f, 0.54f}, &m_gridTex, {32.0f, 1.0f});
    add_static_box({0.0f, 0.75f,  32.0f}, {64.0f, 1.5f, 1.0f}, {0.42f, 0.46f, 0.54f}, &m_gridTex, {32.0f, 1.0f});
    add_static_box({-32.0f, 0.75f, 0.0f}, {1.0f, 1.5f, 64.0f}, {0.42f, 0.46f, 0.54f}, &m_gridTex, {32.0f, 1.0f});
    add_static_box({ 32.0f, 0.75f, 0.0f}, {1.0f, 1.5f, 64.0f}, {0.42f, 0.46f, 0.54f}, &m_gridTex, {32.0f, 1.0f});

    // Stepped parkour platforms
    add_static_box({ 5.0f, 0.5f, -5.0f},  {3.2f, 1.0f, 3.2f}, {0.85f, 0.55f, 0.35f}, &m_crateTex, {2.0f, 1.0f});
    add_static_box({ 9.5f, 1.1f, -5.0f},  {3.2f, 2.2f, 3.2f}, {0.80f, 0.48f, 0.30f}, &m_crateTex, {2.0f, 2.0f});
    add_static_box({14.0f, 1.8f, -5.0f},  {3.6f, 3.6f, 3.6f}, {0.75f, 0.42f, 0.28f}, &m_crateTex, {2.0f, 2.0f});
    add_static_box({14.0f, 2.6f, -10.5f}, {4.0f, 5.2f, 4.0f}, {0.35f, 0.65f, 0.85f}, &m_gridTex,  {2.0f, 3.0f});

    // Crates cluster on left side
    add_static_box({-6.5f, 0.75f, -4.0f}, {1.5f, 1.5f, 1.5f}, {0.92f, 0.72f, 0.42f}, &m_crateTex);
    add_static_box({-8.2f, 0.75f, -4.3f}, {1.5f, 1.5f, 1.5f}, {0.86f, 0.66f, 0.38f}, &m_crateTex);
    add_static_box({-7.3f, 2.25f, -4.1f}, {1.5f, 1.5f, 1.5f}, {0.95f, 0.78f, 0.48f}, &m_crateTex);

    // Tall central archway / pillars
    add_static_box({-3.0f, 2.5f, -14.0f}, {1.6f, 5.0f, 1.6f}, {0.70f, 0.75f, 0.82f}, &m_gridTex, {1.0f, 3.0f});
    add_static_box({ 3.0f, 2.5f, -14.0f}, {1.6f, 5.0f, 1.6f}, {0.70f, 0.75f, 0.82f}, &m_gridTex, {1.0f, 3.0f});
    add_static_box({ 0.0f, 5.5f, -14.0f}, {8.2f, 1.0f, 1.8f}, {0.48f, 0.55f, 0.66f}, &m_gridTex, {4.0f, 1.0f});

    // Bounce pad in front of the archway
    {
        Entity pad;
        pad.kind = EntityKind::BouncePad;
        pad.position = {0.0f, 0.15f, -10.0f};
        pad.scale = {2.2f, 0.30f, 2.2f};
        pad.color = {0.15f, 0.92f, 0.80f};
        pad.mesh = &m_unitBox;
        pad.texture = &m_gridTex;
        pad.solid = true;
        m_entities.push_back(pad);
    }

    // Floating spinning showcase cube (non-solid decorative entity)
    {
        Entity cube;
        cube.kind = EntityKind::SpinningCube;
        cube.position = {-9.0f, 2.6f, 4.0f};
        cube.baseY = 2.6f;
        cube.scale = {1.3f, 1.3f, 1.3f};
        cube.color = {0.95f, 0.40f, 0.55f};
        cube.mesh = &m_unitBox;
        cube.texture = &m_checkerTex;
        cube.solid = false;
        cube.spinSpeedDeg = 48.0f;
        cube.bobAmplitude = 0.35f;
        cube.bobSpeed = 2.2f;
        m_entities.push_back(cube);
    }

    // Collectible crystals around the arena & on platforms
    add_collectible({ 0.0f, 1.2f, -6.0f}, 0.0f);
    add_collectible({ 5.0f, 2.0f, -5.0f}, 0.8f);
    add_collectible({14.0f, 4.6f, -5.0f}, 1.6f);
    add_collectible({14.0f, 6.2f, -10.5f}, 2.4f);
    add_collectible({-7.3f, 4.0f, -4.1f}, 3.2f);
    add_collectible({ 0.0f, 7.0f, -14.0f}, 4.0f);

    rebuild_colliders();
}

void World::destroy() {
    m_entities.clear();
    m_solidColliders.clear();
    m_groundPlane.destroy();
    m_unitBox.destroy();
    m_crystalMesh.destroy();
    m_whiteTex.destroy();
    m_checkerTex.destroy();
    m_gridTex.destroy();
    m_crateTex.destroy();
}

void World::add_static_box(const glm::vec3& center,
                           const glm::vec3& size,
                           const glm::vec3& color,
                           const Texture2D* tex,
                           glm::vec2 texScale) {
    Entity e;
    e.kind = EntityKind::StaticBlock;
    e.position = center;
    e.scale = size;
    e.color = color;
    e.texScale = texScale;
    e.mesh = &m_unitBox;
    e.texture = tex;
    e.solid = true;
    m_entities.push_back(e);
}

void World::add_collectible(const glm::vec3& pos, float phase) {
    Entity c;
    c.kind = EntityKind::Collectible;
    c.position = pos;
    c.baseY = pos.y;
    c.scale = glm::vec3(1.0f);
    c.color = {0.30f, 0.95f, 0.65f};
    c.mesh = &m_crystalMesh;
    c.texture = &m_whiteTex;
    c.solid = false;
    c.spinSpeedDeg = 95.0f;
    c.bobAmplitude = 0.22f;
    c.bobSpeed = 3.0f;
    c.phaseOffset = phase;
    m_entities.push_back(c);
    ++m_totalCollectibles;
}

void World::rebuild_colliders() {
    m_solidColliders.clear();
    // Ground floor slab covering the arena
    m_solidColliders.push_back({{-40.0f, -2.0f, -40.0f}, {40.0f, 0.0f, 40.0f}});

    for (const Entity& e : m_entities) {
        if (e.solid && e.active) {
            m_solidColliders.push_back(AABB::from_center_extents(e.position, e.scale * 0.5f));
        }
    }
}

void World::reset_collectibles() {
    m_collectedCount = 0;
    for (Entity& e : m_entities) {
        if (e.kind == EntityKind::Collectible) {
            e.active = true;
        }
    }
}

void World::update(float elapsed, float dt) {
    for (Entity& e : m_entities) {
        if (!e.active) continue;

        if (e.spinSpeedDeg != 0.0f) {
            e.rotationDeg.y += e.spinSpeedDeg * dt;
        }
        if (e.bobAmplitude != 0.0f) {
            e.position.y = e.baseY + std::sin(elapsed * e.bobSpeed + e.phaseOffset) * e.bobAmplitude;
        }
    }
}

void World::render(Shader& shader) const {
    // Ground plane
    m_checkerTex.bind(0);
    shader.set_int("uTexture", 0);
    shader.set_mat4("uModel", glm::mat4(1.0f));
    shader.set_vec3("uColor", {0.58f, 0.66f, 0.72f});
    shader.set_vec2("uTexScale", {24.0f, 24.0f});
    m_groundPlane.draw();

    // Entities
    for (const Entity& e : m_entities) {
        if (!e.active || !e.mesh) continue;

        glm::mat4 model(1.0f);
        model = glm::translate(model, e.position);
        model = glm::rotate(model, glm::radians(e.rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, e.scale);

        if (e.texture) {
            e.texture->bind(0);
        } else {
            m_whiteTex.bind(0);
        }
        shader.set_mat4("uModel", model);
        shader.set_vec3("uColor", e.color);
        shader.set_vec2("uTexScale", e.texScale);
        e.mesh->draw();
    }
}
