#pragma once

#include "gfx/mesh.hpp"
#include "gfx/texture.hpp"
#include "scene/entity.hpp"
#include "scene/physics.hpp"
#include <vector>

class Shader;

/// Owns starter 3D level geometry, procedural textures/meshes, colliders, and entities.
class World {
public:
    void init();
    void destroy();
    void update(float elapsed, float dt);
    void render(Shader& shader) const;
    void reset_collectibles();

    const std::vector<AABB>& solid_colliders() const { return m_solidColliders; }
    std::vector<Entity>& entities() { return m_entities; }
    const std::vector<Entity>& entities() const { return m_entities; }

    int collected_count() const { return m_collectedCount; }
    int total_collectibles() const { return m_totalCollectibles; }
    void increment_collected() { ++m_collectedCount; }

    const Mesh& box_mesh() const { return m_unitBox; }
    const Texture2D& white_tex() const { return m_whiteTex; }

private:
    void add_static_box(const glm::vec3& center,
                        const glm::vec3& size,
                        const glm::vec3& color,
                        const Texture2D* tex,
                        glm::vec2 texScale = {1.0f, 1.0f});
    void add_collectible(const glm::vec3& pos, float phase);
    void rebuild_colliders();

    Mesh m_groundPlane;
    Mesh m_unitBox;
    Mesh m_crystalMesh;

    Texture2D m_whiteTex;
    Texture2D m_checkerTex;
    Texture2D m_gridTex;
    Texture2D m_crateTex;

    std::vector<Entity> m_entities;
    std::vector<AABB> m_solidColliders;
    int m_collectedCount = 0;
    int m_totalCollectibles = 0;
};
