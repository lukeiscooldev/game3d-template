#include "scene/world.hpp"
#include "gfx/shader.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace {

float rand_float(float lo, float hi) {
    const float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
    return lo + t * (hi - lo);
}

glm::vec3 random_spread_dir(const glm::vec3& dir, float spreadDeg) {
    if (spreadDeg <= 0.001f) return glm::normalize(dir);
    const float rad = glm::radians(spreadDeg);
    const glm::vec3 up = std::abs(dir.y) < 0.95f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
    const glm::vec3 right = glm::normalize(glm::cross(dir, up));
    const glm::vec3 realUp = glm::normalize(glm::cross(right, dir));

    const float rx = rand_float(-1.0f, 1.0f) * rad;
    const float ry = rand_float(-1.0f, 1.0f) * rad;
    return glm::normalize(dir + right * rx + realUp * ry);
}

} // namespace

void World::init() {
    m_groundPlane = Mesh::create_plane(130.0f, 130.0f);
    m_unitBox = Mesh::create_box(1.0f, 1.0f, 1.0f);
    m_unitWedge = Mesh::create_wedge(1.0f, 1.0f, 1.0f);
    m_unitCylinder = Mesh::create_cylinder(0.5f, 1.0f, 16);
    m_unitSphere = Mesh::create_sphere(0.5f, 8, 12);
    m_crystalMesh = Mesh::create_octahedron(0.42f);

    m_whiteTex = Texture2D::make_white();
    m_checkerTex = Texture2D::make_checker(128, 4);
    m_gridTex = Texture2D::make_grid_tile(128);
    m_crateTex = Texture2D::make_crate(128);
    m_asphaltTex = Texture2D::make_asphalt(128);
    m_roadStripeTex = Texture2D::make_road_stripe(128);
    m_sidewalkTex = Texture2D::make_sidewalk(128);
    m_facadeTex = Texture2D::make_building_facade(128);
    m_barrelTex = Texture2D::make_barrel(128);

    load_map(MapId::TestArena);
}

void World::destroy() {
    m_entities.clear();
    m_solidColliders.clear();
    m_ramps.clear();
    m_movingPlatforms.clear();
    m_platformStates.clear();
    m_props.clear();
    m_pickups.clear();
    m_targets.clear();
    m_projectiles.clear();
    m_tracers.clear();
    m_particles.clear();

    m_groundPlane.destroy();
    m_unitBox.destroy();
    m_unitWedge.destroy();
    m_unitCylinder.destroy();
    m_unitSphere.destroy();
    m_crystalMesh.destroy();

    m_whiteTex.destroy();
    m_checkerTex.destroy();
    m_gridTex.destroy();
    m_crateTex.destroy();
    m_asphaltTex.destroy();
    m_roadStripeTex.destroy();
    m_sidewalkTex.destroy();
    m_facadeTex.destroy();
    m_barrelTex.destroy();
}

void World::load_map(MapId mapId) {
    m_mapId = mapId;
    m_entities.clear();
    m_solidColliders.clear();
    m_ramps.clear();
    m_movingPlatforms.clear();
    m_platformStates.clear();
    m_props.clear();
    m_pickups.clear();
    m_targets.clear();
    m_projectiles.clear();
    m_tracers.clear();
    m_particles.clear();
    m_collectedCrystals = 0;
    m_totalCrystals = 0;

    if (mapId == MapId::TestArena) {
        build_test_arena();
    } else {
        build_downtown_city();
    }

    rebuild_static_colliders();
}

void World::add_static_box(const glm::vec3& center,
                           const glm::vec3& size,
                           const glm::vec3& color,
                           const Texture2D* tex,
                           glm::vec2 texScale,
                           bool solid) {
    Entity e;
    e.kind = EntityKind::StaticBlock;
    e.position = center;
    e.scale = size;
    e.color = color;
    e.texScale = texScale;
    e.mesh = &m_unitBox;
    e.texture = tex;
    e.solid = solid;
    m_entities.push_back(e);
}

void World::add_ramp(const glm::vec3& center,
                     const glm::vec3& size,
                     SlopeDir dir,
                     const glm::vec3& color,
                     const Texture2D* tex) {
    RampCollider rc;
    rc.min = center - size * 0.5f;
    rc.max = center + size * 0.5f;
    rc.dir = dir;
    m_ramps.push_back(rc);

    Entity e;
    e.kind = EntityKind::Ramp;
    e.position = center;
    e.rotationDeg.y = rc.rotation_deg_y();
    e.scale = size;
    e.color = color;
    e.texScale = {std::max(1.0f, size.x * 0.5f), std::max(1.0f, size.z * 0.5f)};
    e.mesh = &m_unitWedge;
    e.texture = tex;
    e.solid = false; // Handled via m_ramps
    m_entities.push_back(e);
}

void World::add_bounce_pad(const glm::vec3& center, const glm::vec3& size) {
    Entity pad;
    pad.kind = EntityKind::BouncePad;
    pad.position = center;
    pad.scale = size;
    pad.color = {0.15f, 0.92f, 0.80f};
    pad.mesh = &m_unitBox;
    pad.texture = &m_gridTex;
    pad.solid = true;
    m_entities.push_back(pad);
}

void World::add_moving_platform(const glm::vec3& a,
                                const glm::vec3& b,
                                const glm::vec3& size,
                                float speed,
                                float phase,
                                const glm::vec3& color) {
    MovingPlatform mp;
    mp.startPos = a;
    mp.endPos = b;
    mp.size = size;
    mp.speed = speed;
    mp.phase = phase;
    mp.color = color;
    mp.currentPos = a;
    m_movingPlatforms.push_back(mp);
    m_platformStates.push_back({AABB::from_center_extents(a, size * 0.5f), {0, 0, 0}});
}

void World::add_prop(const glm::vec3& pos,
                     const glm::vec3& size,
                     float mass,
                     const glm::vec3& color,
                     bool explosive,
                     bool isBarrel) {
    RigidProp p;
    p.position = pos;
    p.halfExtents = size * 0.5f;
    p.mass = mass;
    p.color = color;
    p.explosive = explosive;
    p.isBarrel = isBarrel;
    p.hp = explosive ? 35.0f : 120.0f;
    p.maxHp = p.hp;
    m_props.push_back(p);
}

void World::add_pickup(PickupKind kind, const glm::vec3& pos, int value, float phase) {
    Pickup pk;
    pk.kind = kind;
    pk.position = pos;
    pk.baseY = pos.y;
    pk.value = value;
    pk.phase = phase;
    m_pickups.push_back(pk);
    if (kind == PickupKind::Crystal) {
        ++m_totalCrystals;
    }
}

void World::add_target(const glm::vec3& patrolA,
                       const glm::vec3& patrolB,
                       float speed,
                       bool isRival,
                       const glm::vec3& shirtCol) {
    TargetActor t;
    t.patrolA = patrolA;
    t.patrolB = patrolB;
    t.position = patrolA;
    t.moveSpeed = speed;
    t.isRival = isRival;
    t.shirtColor = shirtCol;
    t.hp = isRival ? 100.0f : 80.0f;
    t.maxHp = t.hp;
    m_targets.push_back(t);
}

void World::rebuild_static_colliders() {
    m_solidColliders.clear();
    m_solidColliders.push_back({{-75.0f, -2.5f, -75.0f}, {75.0f, 0.0f, 75.0f}});
    for (const Entity& e : m_entities) {
        if (e.solid && e.active) {
            m_solidColliders.push_back(AABB::from_center_extents(e.position, e.scale * 0.5f));
        }
    }
}

void World::build_test_arena() {
    m_spawnPoint = {0.0f, 1.2f, 10.0f};
    m_groundTex = &m_checkerTex;
    m_groundColor = {0.58f, 0.66f, 0.72f};
    m_groundTexScale = {32.0f, 32.0f};

    // Perimeter walls (100m x 100m)
    add_static_box({0.0f, 1.2f, -50.0f}, {100.0f, 2.4f, 1.5f}, {0.42f, 0.46f, 0.54f}, &m_gridTex, {40.0f, 1.0f});
    add_static_box({0.0f, 1.2f,  50.0f}, {100.0f, 2.4f, 1.5f}, {0.42f, 0.46f, 0.54f}, &m_gridTex, {40.0f, 1.0f});
    add_static_box({-50.0f, 1.2f, 0.0f}, {1.5f, 2.4f, 100.0f}, {0.42f, 0.46f, 0.54f}, &m_gridTex, {40.0f, 1.0f});
    add_static_box({ 50.0f, 1.2f, 0.0f}, {1.5f, 2.4f, 100.0f}, {0.42f, 0.46f, 0.54f}, &m_gridTex, {40.0f, 1.0f});

    // Central Spawn Plaza & Archway
    add_static_box({-3.5f, 2.5f, -6.0f}, {1.6f, 5.0f, 1.6f}, {0.72f, 0.76f, 0.84f}, &m_gridTex, {1.0f, 3.0f});
    add_static_box({ 3.5f, 2.5f, -6.0f}, {1.6f, 5.0f, 1.6f}, {0.72f, 0.76f, 0.84f}, &m_gridTex, {1.0f, 3.0f});
    add_static_box({ 0.0f, 5.5f, -6.0f}, {9.2f, 1.0f, 1.8f}, {0.48f, 0.56f, 0.68f}, &m_gridTex, {4.0f, 1.0f});
    add_bounce_pad({0.0f, 0.15f, -2.0f}, {2.4f, 0.30f, 2.4f});

    // East Zone: Ramps, Moving Platforms & Parkour Tower
    add_ramp({11.0f, 1.0f, 2.0f}, {4.2f, 2.0f, 6.5f}, SlopeDir::NegZ, {0.82f, 0.58f, 0.32f}, &m_gridTex);
    add_static_box({11.0f, 1.0f, -3.5f}, {4.2f, 2.0f, 4.5f}, {0.65f, 0.50f, 0.36f}, &m_crateTex, {2.0f, 1.0f});
    add_moving_platform({17.5f, 2.0f, -3.5f}, {25.5f, 2.0f, -3.5f}, {3.6f, 0.5f, 3.6f}, 0.85f, 0.0f, {0.25f, 0.75f, 0.92f});
    add_static_box({30.5f, 1.8f, -3.5f}, {5.0f, 3.6f, 5.0f}, {0.35f, 0.62f, 0.84f}, &m_gridTex, {2.0f, 2.0f});
    add_bounce_pad({30.5f, 3.75f, -3.5f}, {2.2f, 0.3f, 2.2f});
    add_static_box({30.5f, 4.2f, -12.5f}, {6.0f, 8.4f, 6.0f}, {0.28f, 0.50f, 0.74f}, &m_gridTex, {3.0f, 4.0f});
    add_moving_platform({22.0f, 4.5f, -12.5f}, {22.0f, 8.2f, -12.5f}, {3.4f, 0.5f, 3.4f}, 0.95f, 1.1f, {0.95f, 0.68f, 0.25f});

    // West Zone: Physics Playground (ramps, stacked pushable/shootable crates, barrel pyramid)
    add_ramp({-12.0f, 0.9f, 5.0f}, {5.0f, 1.8f, 6.0f}, SlopeDir::NegZ, {0.40f, 0.70f, 0.82f}, &m_gridTex);
    add_ramp({-19.0f, 1.4f, 2.0f}, {5.0f, 2.8f, 7.0f}, SlopeDir::PosX, {0.84f, 0.48f, 0.32f}, &m_gridTex);

    // Stackable physics crates
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3 - row; ++col) {
            const float x = -14.0f + (col * 1.25f) + (row * 0.62f);
            const float y = 0.60f + row * 1.15f;
            add_prop({x, y, -7.0f}, {1.1f, 1.1f, 1.1f}, 1.2f, {0.92f, 0.72f, 0.42f}, false, false);
        }
    }

    // Explosive barrels cluster
    add_prop({-22.0f, 0.65f, -9.0f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);
    add_prop({-20.8f, 0.65f, -9.0f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);
    add_prop({-21.4f, 0.65f, -7.8f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);
    add_prop({-21.4f, 1.95f, -8.6f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);

    // North Zone: Shooting Range Lanes & Moving Targets
    add_static_box({0.0f, 0.7f, -20.0f}, {22.0f, 1.4f, 1.0f}, {0.55f, 0.58f, 0.64f}, &m_gridTex, {11.0f, 1.0f});
    add_static_box({0.0f, 2.5f, -42.0f}, {26.0f, 5.0f, 1.5f}, {0.46f, 0.50f, 0.56f}, &m_gridTex, {12.0f, 2.0f});
    add_target({-8.0f, 0.9f, -25.0f}, {8.0f, 0.9f, -25.0f}, 2.4f, false, {0.95f, 0.45f, 0.20f});
    add_target({8.0f, 0.9f, -31.0f}, {-8.0f, 0.9f, -31.0f}, 3.4f, false, {0.95f, 0.30f, 0.25f});
    add_target({-6.0f, 0.9f, -37.0f}, {6.0f, 0.9f, -37.0f}, 4.2f, true, {0.20f, 0.22f, 0.28f});
    add_prop({-4.5f, 0.65f, -28.0f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);
    add_prop({ 4.5f, 0.65f, -34.0f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);

    // Decorative spinning cube
    {
        Entity cube;
        cube.kind = EntityKind::SpinningCube;
        cube.position = {-8.5f, 2.8f, 8.0f};
        cube.baseY = 2.8f;
        cube.scale = {1.3f, 1.3f, 1.3f};
        cube.color = {0.95f, 0.40f, 0.55f};
        cube.mesh = &m_unitBox;
        cube.texture = &m_checkerTex;
        cube.solid = false;
        cube.spinSpeedDeg = 48.0f;
        cube.bobAmplitude = 0.35f;
        m_entities.push_back(cube);
    }

    // Pickups across zones
    add_pickup(PickupKind::Crystal, {0.0f, 6.8f, -6.0f}, 1, 0.0f);
    add_pickup(PickupKind::Crystal, {11.0f, 2.9f, -3.5f}, 1, 0.8f);
    add_pickup(PickupKind::Crystal, {30.5f, 9.2f, -12.5f}, 1, 1.6f);
    add_pickup(PickupKind::Crystal, {-19.0f, 3.6f, 2.0f}, 1, 2.4f);
    add_pickup(PickupKind::Crystal, {0.0f, 1.2f, -39.0f}, 1, 3.2f);

    add_pickup(PickupKind::Ammo, {-3.5f, 0.9f, 5.0f}, 1, 0.5f);
    add_pickup(PickupKind::Armor, {3.5f, 0.9f, 5.0f}, 50, 1.4f);
    add_pickup(PickupKind::Health, {0.0f, 0.9f, -17.5f}, 40, 2.2f);
    add_pickup(PickupKind::Cash, {-14.0f, 0.9f, -11.0f}, 250, 0.9f);
}

void World::build_downtown_city() {
    m_spawnPoint = {0.0f, 1.2f, 18.0f};
    m_groundTex = &m_asphaltTex;
    m_groundColor = {0.52f, 0.54f, 0.58f};
    m_groundTexScale = {36.0f, 36.0f};

    // City perimeter boundary walls
    add_static_box({0.0f, 2.0f, -60.0f}, {120.0f, 4.0f, 2.0f}, {0.35f, 0.38f, 0.44f}, &m_gridTex, {48.0f, 2.0f});
    add_static_box({0.0f, 2.0f,  60.0f}, {120.0f, 4.0f, 2.0f}, {0.35f, 0.38f, 0.44f}, &m_gridTex, {48.0f, 2.0f});
    add_static_box({-60.0f, 2.0f, 0.0f}, {2.0f, 4.0f, 120.0f}, {0.35f, 0.38f, 0.44f}, &m_gridTex, {48.0f, 2.0f});
    add_static_box({ 60.0f, 2.0f, 0.0f}, {2.0f, 4.0f, 120.0f}, {0.35f, 0.38f, 0.44f}, &m_gridTex, {48.0f, 2.0f});

    // North-South & East-West road stripe decals (non-solid flat road markings)
    add_static_box({0.0f, 0.02f, 0.0f}, {11.0f, 0.04f, 114.0f}, {0.82f, 0.84f, 0.88f}, &m_roadStripeTex, {1.0f, 18.0f}, false);
    add_static_box({0.0f, 0.025f, 0.0f}, {114.0f, 0.04f, 11.0f}, {0.82f, 0.84f, 0.88f}, &m_asphaltTex, {18.0f, 1.0f}, false);

    // 4 Quadrant Sidewalk Blocks (raised 0.25m curbs)
    add_static_box({-32.0f, 0.12f, -32.0f}, {44.0f, 0.24f, 44.0f}, {0.82f, 0.80f, 0.76f}, &m_sidewalkTex, {14.0f, 14.0f});
    add_static_box({ 32.0f, 0.12f, -32.0f}, {44.0f, 0.24f, 44.0f}, {0.82f, 0.80f, 0.76f}, &m_sidewalkTex, {14.0f, 14.0f});
    add_static_box({-32.0f, 0.12f,  32.0f}, {44.0f, 0.24f, 44.0f}, {0.82f, 0.80f, 0.76f}, &m_sidewalkTex, {14.0f, 14.0f});
    add_static_box({ 32.0f, 0.12f,  32.0f}, {44.0f, 0.24f, 44.0f}, {0.82f, 0.80f, 0.76f}, &m_sidewalkTex, {14.0f, 14.0f});

    // NW Quadrant: Downtown Tower + Rooftop Ramp + Plaza Fountain
    add_static_box({-26.0f, 7.0f, -26.0f}, {14.0f, 14.0f, 14.0f}, {0.65f, 0.72f, 0.84f}, &m_facadeTex, {3.0f, 4.0f});
    add_static_box({-41.0f, 4.5f, -28.0f}, {10.0f, 9.0f, 12.0f}, {0.82f, 0.62f, 0.52f}, &m_facadeTex, {2.0f, 3.0f});
    // Rooftop access bounce vent + bridge
    add_bounce_pad({-16.5f, 0.40f, -26.0f}, {2.6f, 0.3f, 2.6f});
    add_static_box({-33.5f, 9.2f, -26.0f}, {7.0f, 0.6f, 4.0f}, {0.55f, 0.58f, 0.65f}, &m_gridTex, {3.0f, 1.0f});

    // NE Quadrant: Commercial Complex + Stunt Ramp Yard + Alleyway
    add_static_box({26.0f, 5.5f, -34.0f}, {16.0f, 11.0f, 12.0f}, {0.72f, 0.78f, 0.70f}, &m_facadeTex, {3.0f, 3.0f});
    add_static_box({42.0f, 8.0f, -22.0f}, {12.0f, 16.0f, 14.0f}, {0.58f, 0.64f, 0.78f}, &m_facadeTex, {2.0f, 4.0f});
    add_ramp({20.0f, 1.6f, -18.0f}, {5.2f, 2.8f, 8.0f}, SlopeDir::PosZ, {0.95f, 0.68f, 0.25f}, &m_gridTex);
    add_moving_platform({26.0f, 3.2f, -20.0f}, {26.0f, 11.2f, -20.0f}, {3.6f, 0.5f, 3.6f}, 0.75f, 0.0f, {0.30f, 0.82f, 0.90f});

    // SW Quadrant: Parking & Cargo Yard (shipping crates + barrels + stunt ramp)
    add_static_box({-38.0f, 3.5f, 36.0f}, {16.0f, 7.0f, 14.0f}, {0.76f, 0.72f, 0.66f}, &m_facadeTex, {3.0f, 2.0f});
    add_static_box({-20.0f, 2.0f, 24.0f}, {7.0f, 4.0f, 3.0f}, {0.88f, 0.42f, 0.30f}, &m_crateTex, {3.0f, 2.0f}); // Red shipping container
    add_static_box({-20.0f, 2.0f, 34.0f}, {7.0f, 4.0f, 3.0f}, {0.28f, 0.55f, 0.85f}, &m_crateTex, {3.0f, 2.0f}); // Blue shipping container
    add_ramp({-14.0f, 1.3f, 29.0f}, {4.5f, 2.2f, 6.5f}, SlopeDir::NegZ, {0.92f, 0.75f, 0.30f}, &m_gridTex);

    // SE Quadrant: Civic Plaza, Fountain & Mid-rise Apartments
    add_static_box({34.0f, 6.0f, 34.0f}, {16.0f, 12.0f, 16.0f}, {0.85f, 0.76f, 0.62f}, &m_facadeTex, {3.0f, 3.0f});
    // Fountain monument in SE plaza
    add_static_box({18.0f, 0.6f, 22.0f}, {7.5f, 0.8f, 7.5f}, {0.78f, 0.82f, 0.86f}, &m_sidewalkTex, {3.0f, 3.0f});
    add_static_box({18.0f, 1.8f, 22.0f}, {2.4f, 2.4f, 2.4f}, {0.35f, 0.75f, 0.92f}, &m_gridTex, {1.0f, 1.0f});

    // Streetlights along main avenues (decorative poles + glowing heads)
    for (float z : {-40.0f, -16.0f, 16.0f, 40.0f}) {
        add_static_box({-7.2f, 2.6f, z}, {0.28f, 5.2f, 0.28f}, {0.24f, 0.26f, 0.30f}, &m_whiteTex);
        add_static_box({-6.5f, 5.1f, z}, {1.6f, 0.22f, 0.35f}, {1.0f, 0.92f, 0.62f}, &m_whiteTex, {1, 1}, false);
        add_static_box({ 7.2f, 2.6f, z}, {0.28f, 5.2f, 0.28f}, {0.24f, 0.26f, 0.30f}, &m_whiteTex);
        add_static_box({ 6.5f, 5.1f, z}, {1.6f, 0.22f, 0.35f}, {1.0f, 0.92f, 0.62f}, &m_whiteTex, {1, 1}, false);
    }

    // Dynamic physics crates & explosive street barrels
    add_prop({-16.0f, 0.8f, 18.0f}, {1.1f, 1.1f, 1.1f}, 1.2f, {0.92f, 0.72f, 0.42f}, false, false);
    add_prop({-14.5f, 0.8f, 18.2f}, {1.1f, 1.1f, 1.1f}, 1.2f, {0.92f, 0.72f, 0.42f}, false, false);
    add_prop({-15.2f, 2.0f, 18.1f}, {1.1f, 1.1f, 1.1f}, 1.2f, {0.92f, 0.72f, 0.42f}, false, false);

    add_prop({ 9.5f, 0.85f, -12.0f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);
    add_prop({ 11.0f, 0.85f, -12.0f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);
    add_prop({-11.0f, 0.85f, -14.0f}, {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);
    add_prop({ 22.0f, 0.85f, 14.0f},  {0.85f, 1.25f, 0.85f}, 1.5f, {0.92f, 0.22f, 0.18f}, true, true);

    // Street Patrol Rivals & Targets
    add_target({-4.0f, 0.9f, -12.0f}, {4.0f, 0.9f, -26.0f}, 2.4f, true, {0.18f, 0.20f, 0.26f});
    add_target({12.0f, 1.15f, -14.0f}, {28.0f, 1.15f, -14.0f}, 2.6f, true, {0.72f, 0.18f, 0.22f});
    add_target({-28.0f, 1.15f, 16.0f}, {-12.0f, 1.15f, 40.0f}, 2.5f, true, {0.20f, 0.45f, 0.75f});
    add_target({12.0f, 1.15f, 30.0f}, {24.0f, 1.15f, 16.0f}, 2.3f, true, {0.65f, 0.28f, 0.72f});

    // Pickups across the city
    add_pickup(PickupKind::Crystal, {-26.0f, 15.2f, -26.0f}, 1, 0.0f);
    add_pickup(PickupKind::Crystal, {26.0f, 12.2f, -34.0f}, 1, 0.8f);
    add_pickup(PickupKind::Crystal, {-20.0f, 5.2f, 24.0f}, 1, 1.6f);
    add_pickup(PickupKind::Crystal, {18.0f, 4.2f, 22.0f}, 1, 2.4f);

    add_pickup(PickupKind::Cash, {0.0f, 1.0f, 0.0f}, 250, 0.3f);
    add_pickup(PickupKind::Cash, {18.0f, 1.2f, -26.0f}, 300, 1.1f);
    add_pickup(PickupKind::Armor, {-9.0f, 1.2f, 11.0f}, 50, 1.9f);
    add_pickup(PickupKind::Health, {9.0f, 1.2f, 11.0f}, 45, 2.6f);
    add_pickup(PickupKind::Ammo, {0.0f, 1.0f, 26.0f}, 1, 3.1f);
}

void World::spawn_particles(const glm::vec3& pos,
                            const glm::vec3& baseVel,
                            const glm::vec3& color,
                            int count,
                            float spread,
                            float size,
                            float life,
                            float gravityScale) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.position = pos;
        p.velocity = baseVel + glm::vec3(rand_float(-spread, spread),
                                         rand_float(0.0f, spread),
                                         rand_float(-spread, spread));
        p.color = color;
        p.size = size * rand_float(0.65f, 1.35f);
        p.life = life * rand_float(0.6f, 1.25f);
        p.maxLife = p.life;
        p.gravityScale = gravityScale;
        m_particles.push_back(p);
    }
}

WorldRayHit World::raycast_world(const glm::vec3& origin,
                                 const glm::vec3& dir,
                                 float maxDist,
                                 bool includeTargets) const {
    WorldRayHit best;
    best.dist = maxDist;

    auto test_box = [&](const AABB& box, WorldRayHit::Kind kind, int index) {
        float d = best.dist;
        glm::vec3 n;
        if (raycast_aabb_detail(origin, dir, best.dist, box, d, n)) {
            best.hit = true;
            best.dist = d;
            best.point = origin + dir * d;
            best.normal = n;
            best.kind = kind;
            best.index = index;
        }
    };

    for (size_t i = 0; i < m_solidColliders.size(); ++i) {
        test_box(m_solidColliders[i], WorldRayHit::Kind::Static, static_cast<int>(i));
    }
    for (size_t i = 0; i < m_platformStates.size(); ++i) {
        test_box(m_platformStates[i].box, WorldRayHit::Kind::Static, static_cast<int>(i));
    }
    for (size_t i = 0; i < m_ramps.size(); ++i) {
        test_box({m_ramps[i].min, m_ramps[i].max}, WorldRayHit::Kind::Static, static_cast<int>(i));
    }
    for (size_t i = 0; i < m_props.size(); ++i) {
        if (m_props[i].active) {
            test_box(m_props[i].aabb(), WorldRayHit::Kind::Prop, static_cast<int>(i));
        }
    }
    if (includeTargets) {
        for (size_t i = 0; i < m_targets.size(); ++i) {
            if (m_targets[i].alive) {
                test_box(AABB::from_center_extents(m_targets[i].position, m_targets[i].halfExtents),
                         WorldRayHit::Kind::Target,
                         static_cast<int>(i));
            }
        }
    }

    return best;
}

void World::trigger_explosion(const glm::vec3& center,
                              float radius,
                              float maxDamage,
                              float maxImpulse,
                              const glm::vec3& playerPos,
                              float& outPlayerDamage,
                              glm::vec3& outPlayerKnockback,
                              int& outCashGained,
                              int& outWantedGained) {
    spawn_particles(center, {0, 3.0f, 0}, {1.0f, 0.55f, 0.12f}, 26, 9.0f, 0.35f, 0.65f, 0.4f);
    spawn_particles(center, {0, 4.5f, 0}, {0.25f, 0.25f, 0.28f}, 16, 5.5f, 0.45f, 0.95f, -0.15f);

    // Blast nearby rigid props (and chain-detonate barrels!)
    for (size_t i = 0; i < m_props.size(); ++i) {
        RigidProp& prop = m_props[i];
        if (!prop.active) continue;
        glm::vec3 diff = prop.position - center;
        const float dist = glm::length(diff);
        if (dist < radius) {
            const float falloff = 1.0f - (dist / radius);
            const glm::vec3 dir = dist > 0.01f ? (diff / dist) : glm::vec3(0, 1, 0);
            prop.velocity += (dir + glm::vec3(0, 0.65f, 0)) * (maxImpulse * falloff / std::max(prop.mass, 0.5f));
            prop.angularVel += glm::vec3(rand_float(-240, 240), rand_float(-240, 240), rand_float(-240, 240));
            prop.hp -= maxDamage * falloff;
            prop.hitFlash = 1.0f;
            if (prop.explosive && prop.hp <= 0.0f) {
                prop.active = false;
                trigger_explosion(prop.position, 7.0f, 130.0f, 22.0f, playerPos,
                                  outPlayerDamage, outPlayerKnockback, outCashGained, outWantedGained);
            }
        }
    }

    // Blast nearby targets
    for (TargetActor& t : m_targets) {
        if (!t.alive) continue;
        glm::vec3 diff = t.position - center;
        const float dist = glm::length(diff);
        if (dist < radius) {
            const float falloff = 1.0f - (dist / radius);
            t.hp -= maxDamage * falloff;
            t.hitFlash = 1.0f;
            t.alerted = true;
            const glm::vec3 dir = dist > 0.01f ? (diff / dist) : glm::vec3(0, 1, 0);
            t.velocity += (dir + glm::vec3(0, 0.45f, 0)) * (12.0f * falloff);
            if (t.hp <= 0.0f) {
                t.alive = false;
                t.respawnTimer = 10.0f;
                outCashGained += 150;
                outWantedGained += 1;
                add_pickup(PickupKind::Cash, t.position + glm::vec3(0, 0.6f, 0), 100, 0.0f);
                spawn_particles(t.position, {0, 3.0f, 0}, t.shirtColor, 14, 5.0f, 0.22f, 0.6f, 1.0f);
            }
        }
    }

    // Blast player gently (for fun rocket-jumping / blast awareness)
    const glm::vec3 pDiff = playerPos - center;
    const float pDist = glm::length(pDiff);
    if (pDist < radius) {
        const float falloff = 1.0f - (pDist / radius);
        const glm::vec3 dir = pDist > 0.01f ? (pDiff / pDist) : glm::vec3(0, 1, 0);
        outPlayerKnockback += (dir + glm::vec3(0, 0.55f, 0)) * (14.0f * falloff);
        outPlayerDamage += 28.0f * falloff;
    }
}

ShotOutcome World::fire_weapon(const WeaponSpec& spec,
                               const glm::vec3& rayOrigin,
                               const glm::vec3& rayDir,
                               const glm::vec3& muzzleOrigin) {
    ShotOutcome outcome;

    if (spec.projectile) {
        Projectile rocket;
        rocket.position = muzzleOrigin + rayDir * 0.4f;
        rocket.velocity = random_spread_dir(rayDir, spec.spreadDeg) * 34.0f;
        rocket.color = {0.95f, 0.35f, 0.15f};
        rocket.life = 4.0f;
        rocket.damage = spec.damage;
        rocket.blastRadius = 7.5f;
        rocket.impulse = spec.impulse;
        rocket.isRocket = true;
        rocket.fromPlayer = true;
        m_projectiles.push_back(rocket);
        return outcome;
    }

    for (int p = 0; p < spec.pellets; ++p) {
        const glm::vec3 shotDir = random_spread_dir(rayDir, spec.spreadDeg);
        const WorldRayHit hit = raycast_world(rayOrigin, shotDir, spec.range, true);

        const glm::vec3 endPt = hit.hit ? hit.point : (rayOrigin + shotDir * spec.range);
        if (!spec.melee) {
            m_tracers.push_back({muzzleOrigin, endPt, spec.accentColor, 0.07f, 0.07f});
        }

        if (!hit.hit) continue;

        if (hit.kind == WorldRayHit::Kind::Static) {
            spawn_particles(hit.point + hit.normal * 0.05f, hit.normal * 2.5f,
                            {0.95f, 0.88f, 0.65f}, 4, 2.5f, 0.09f, 0.25f, 0.6f);
        } else if (hit.kind == WorldRayHit::Kind::Prop &&
                   hit.index >= 0 && hit.index < static_cast<int>(m_props.size())) {
            outcome.hitSomething = true;
            RigidProp& prop = m_props[static_cast<size_t>(hit.index)];
            const float massInv = 1.0f / std::max(prop.mass, 0.5f);
            prop.velocity += (shotDir * spec.impulse + glm::vec3(0, 2.2f, 0)) * massInv;
            prop.angularVel += glm::vec3(rand_float(-180, 180), rand_float(-180, 180), rand_float(-180, 180));
            prop.hp -= spec.damage;
            prop.hitFlash = 1.0f;
            spawn_particles(hit.point, hit.normal * 2.5f, prop.color, 6, 3.0f, 0.12f, 0.35f, 0.8f);

            if (prop.explosive && prop.hp <= 0.0f) {
                prop.active = false;
                float dummyDmg = 0.0f;
                glm::vec3 dummyKb(0.0f);
                trigger_explosion(prop.position, 7.5f, 150.0f, 26.0f, rayOrigin,
                                  dummyDmg, dummyKb, outcome.cashGained, outcome.wantedGained);
            }
        } else if (hit.kind == WorldRayHit::Kind::Target &&
                   hit.index >= 0 && hit.index < static_cast<int>(m_targets.size())) {
            outcome.hitSomething = true;
            TargetActor& t = m_targets[static_cast<size_t>(hit.index)];
            t.hp -= spec.damage;
            t.hitFlash = 1.0f;
            t.alerted = true;
            t.velocity += shotDir * (spec.impulse * 0.45f) + glm::vec3(0, 2.0f, 0);
            spawn_particles(hit.point, hit.normal * 2.0f, {0.95f, 0.22f, 0.22f}, 7, 3.2f, 0.12f, 0.35f, 0.9f);

            if (t.hp <= 0.0f) {
                t.alive = false;
                t.respawnTimer = 10.0f;
                outcome.cashGained += t.isRival ? 150 : 75;
                outcome.wantedGained += 1;
                add_pickup(PickupKind::Cash, t.position + glm::vec3(0, 0.6f, 0), 75, 0.0f);
                spawn_particles(t.position, {0, 3.0f, 0}, t.shirtColor, 14, 4.5f, 0.20f, 0.55f, 1.0f);
            }
        }
    }

    return outcome;
}

void World::update(float elapsed,
                   float dt,
                   const glm::vec3& playerPos,
                   int wantedStars,
                   float& outPlayerDamage,
                   glm::vec3& outPlayerKnockback) {
    outPlayerDamage = 0.0f;
    outPlayerKnockback = glm::vec3(0.0f);
    int unusedCash = 0;
    int unusedWanted = 0;

    // 1. Update moving platforms
    for (size_t i = 0; i < m_movingPlatforms.size(); ++i) {
        MovingPlatform& mp = m_movingPlatforms[i];
        const glm::vec3 prev = mp.currentPos;
        const float t = 0.5f - 0.5f * std::cos(elapsed * mp.speed + mp.phase);
        mp.currentPos = mp.startPos + (mp.endPos - mp.startPos) * t;
        mp.delta = mp.currentPos - prev;
        m_platformStates[i] = {AABB::from_center_extents(mp.currentPos, mp.size * 0.5f), mp.delta};
    }

    // 2. Decorative entity animation
    for (Entity& e : m_entities) {
        if (!e.active) continue;
        if (e.spinSpeedDeg != 0.0f) e.rotationDeg.y += e.spinSpeedDeg * dt;
        if (e.bobAmplitude != 0.0f) {
            e.position.y = e.baseY + std::sin(elapsed * e.bobSpeed + e.phaseOffset) * e.bobAmplitude;
        }
    }

    // 3. Pickups spin & bob
    for (Pickup& pk : m_pickups) {
        if (!pk.active) continue;
        pk.rotationDeg += 105.0f * dt;
        pk.position.y = pk.baseY + std::sin(elapsed * 3.0f + pk.phase) * 0.20f;
    }

    // 4. Step dynamic rigid physics props
    step_rigid_props(m_props, dt, m_solidColliders, m_ramps, m_platformStates);

    // 5. Update NPC / Target actors
    for (TargetActor& t : m_targets) {
        if (!t.alive) {
            t.respawnTimer -= dt;
            if (t.respawnTimer <= 0.0f) {
                t.alive = true;
                t.hp = t.maxHp;
                t.position = t.patrolA;
                t.velocity = glm::vec3(0.0f);
                t.alerted = false;
            }
            continue;
        }

        t.hitFlash = std::max(0.0f, t.hitFlash - dt * 5.0f);
        t.velocity.y -= 22.0f * dt;

        const glm::vec3 dest = (t.patrolDir > 0) ? t.patrolB : t.patrolA;
        glm::vec2 toDest(dest.x - t.position.x, dest.z - t.position.z);
        const float dist = glm::length(toDest);
        if (dist < 0.45f) {
            t.patrolDir = -t.patrolDir;
        } else if (dist > 0.001f) {
            toDest /= dist;
            t.velocity.x += (toDest.x * t.moveSpeed - t.velocity.x) * std::min(1.0f, 8.0f * dt);
            t.velocity.z += (toDest.y * t.moveSpeed - t.velocity.z) * std::min(1.0f, 8.0f * dt);
            t.yawDeg = glm::degrees(std::atan2(toDest.x, toDest.y));
            t.walkPhase += t.moveSpeed * dt * 2.4f;
        }

        const CollisionResult res = resolve_character_movement(
            t.position, t.halfExtents, t.velocity, dt, m_solidColliders, m_ramps, m_platformStates, m_props);
        t.position = res.position;
        t.velocity = res.velocity;

        // Rival bots return slow visible projectiles when alerted or wanted >= 1
        if (t.isRival && (t.alerted || wantedStars >= 1)) {
            const glm::vec3 toPlayer = (playerPos + glm::vec3(0, 0.3f, 0)) - (t.position + glm::vec3(0, 0.5f, 0));
            const float pDist = glm::length(toPlayer);
            if (pDist < 32.0f && pDist > 1.0f) {
                t.shootCooldown -= dt;
                if (t.shootCooldown <= 0.0f) {
                    t.shootCooldown = (wantedStars >= 3) ? 1.15f : 1.85f;
                    const glm::vec3 aimDir = glm::normalize(toPlayer);
                    const WorldRayHit los = raycast_world(t.position + glm::vec3(0, 0.5f, 0), aimDir, pDist, false);
                    if (!los.hit || los.dist > pDist - 0.8f) {
                        Projectile bolt;
                        bolt.position = t.position + glm::vec3(0, 0.55f, 0) + aimDir * 0.6f;
                        bolt.velocity = random_spread_dir(aimDir, 3.5f) * 24.0f;
                        bolt.color = {1.0f, 0.25f, 0.22f};
                        bolt.life = 2.0f;
                        bolt.damage = 8.0f;
                        bolt.fromPlayer = false;
                        m_projectiles.push_back(bolt);
                    }
                }
            }
        }
    }

    // 6. Update projectiles (RPG rockets + rival bolts)
    for (Projectile& pr : m_projectiles) {
        if (!pr.active) continue;
        pr.life -= dt;
        if (pr.life <= 0.0f) {
            pr.active = false;
            continue;
        }

        const float stepLen = glm::length(pr.velocity) * dt;
        const glm::vec3 dir = stepLen > 0.0001f ? glm::normalize(pr.velocity) : glm::vec3(0, 0, -1);

        if (pr.isRocket) {
            spawn_particles(pr.position, -dir * 2.0f, {0.82f, 0.82f, 0.85f}, 1, 0.8f, 0.16f, 0.35f, -0.2f);
        }

        const WorldRayHit hit = raycast_world(pr.position, dir, stepLen + 0.15f, pr.fromPlayer);
        if (hit.hit) {
            pr.active = false;
            if (pr.isRocket) {
                trigger_explosion(hit.point, pr.blastRadius, pr.damage, pr.impulse,
                                  playerPos, outPlayerDamage, outPlayerKnockback, unusedCash, unusedWanted);
            } else {
                spawn_particles(hit.point, hit.normal * 2.0f, pr.color, 5, 2.0f, 0.10f, 0.25f, 0.8f);
            }
            continue;
        }

        pr.position += pr.velocity * dt;

        // Rival bolt vs player sphere check
        if (!pr.fromPlayer) {
            const float d = glm::length(pr.position - playerPos);
            if (d < 0.85f) {
                pr.active = false;
                outPlayerDamage += pr.damage;
                spawn_particles(pr.position, {0, 1.0f, 0}, {1.0f, 0.2f, 0.2f}, 6, 3.0f, 0.10f, 0.3f, 0.8f);
            }
        }
    }
    m_projectiles.erase(
        std::remove_if(m_projectiles.begin(), m_projectiles.end(),
                       [](const Projectile& p) { return !p.active; }),
        m_projectiles.end());

    // 7. Update tracers & particles
    for (TracerBeam& tr : m_tracers) tr.life -= dt;
    m_tracers.erase(
        std::remove_if(m_tracers.begin(), m_tracers.end(),
                       [](const TracerBeam& tr) { return tr.life <= 0.0f; }),
        m_tracers.end());

    for (Particle& pt : m_particles) {
        pt.life -= dt;
        pt.velocity.y -= 16.0f * pt.gravityScale * dt;
        pt.position += pt.velocity * dt;
    }
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
                       [](const Particle& pt) { return pt.life <= 0.0f; }),
        m_particles.end());
}

void World::render(Shader& shader) const {
    // 1. Ground plane
    if (m_groundTex) m_groundTex->bind(0);
    else m_whiteTex.bind(0);
    shader.set_int("uTexture", 0);
    shader.set_mat4("uModel", glm::mat4(1.0f));
    shader.set_vec3("uColor", m_groundColor);
    shader.set_vec2("uTexScale", m_groundTexScale);
    m_groundPlane.draw();

    // 2. Static entities & ramps
    for (const Entity& e : m_entities) {
        if (!e.active || !e.mesh) continue;
        glm::mat4 model(1.0f);
        model = glm::translate(model, e.position);
        model = glm::rotate(model, glm::radians(e.rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, e.scale);

        (e.texture ? *e.texture : m_whiteTex).bind(0);
        shader.set_mat4("uModel", model);
        shader.set_vec3("uColor", e.color);
        shader.set_vec2("uTexScale", e.texScale);
        e.mesh->draw();
    }

    // 3. Moving platforms
    m_gridTex.bind(0);
    shader.set_vec2("uTexScale", {2.0f, 2.0f});
    for (const MovingPlatform& mp : m_movingPlatforms) {
        glm::mat4 model(1.0f);
        model = glm::translate(model, mp.currentPos);
        model = glm::scale(model, mp.size);
        shader.set_mat4("uModel", model);
        shader.set_vec3("uColor", mp.color);
        m_unitBox.draw();
    }

    // 4. Dynamic rigid physics props (crates & barrels)
    for (const RigidProp& prop : m_props) {
        if (!prop.active) continue;
        glm::mat4 model(1.0f);
        model = glm::translate(model, prop.position);
        model = glm::rotate(model, glm::radians(prop.rotationDeg.y), glm::vec3(0, 1, 0));
        model = glm::rotate(model, glm::radians(prop.rotationDeg.x), glm::vec3(1, 0, 0));
        model = glm::rotate(model, glm::radians(prop.rotationDeg.z), glm::vec3(0, 0, 1));
        model = glm::scale(model, prop.halfExtents * 2.0f);

        const glm::vec3 col = glm::mix(prop.color, glm::vec3(1.0f, 0.95f, 0.85f), prop.hitFlash);
        shader.set_mat4("uModel", model);
        shader.set_vec3("uColor", col);
        shader.set_vec2("uTexScale", {1.0f, 1.0f});
        if (prop.isBarrel) {
            m_barrelTex.bind(0);
            m_unitCylinder.draw();
        } else {
            m_crateTex.bind(0);
            m_unitBox.draw();
        }
    }

    // 5. Pickups (Crystals, Cash, Medkits, Armor, Ammo)
    for (const Pickup& pk : m_pickups) {
        if (!pk.active) continue;
        glm::mat4 model(1.0f);
        model = glm::translate(model, pk.position);
        model = glm::rotate(model, glm::radians(pk.rotationDeg), glm::vec3(0, 1, 0));

        m_whiteTex.bind(0);
        shader.set_vec2("uTexScale", {1.0f, 1.0f});

        switch (pk.kind) {
        case PickupKind::Crystal:
            shader.set_mat4("uModel", model);
            shader.set_vec3("uColor", {0.30f, 0.95f, 0.65f});
            m_crystalMesh.draw();
            break;
        case PickupKind::Cash:
            model = glm::scale(model, {0.65f, 0.35f, 0.20f});
            shader.set_mat4("uModel", model);
            shader.set_vec3("uColor", {0.22f, 0.85f, 0.35f});
            m_unitBox.draw();
            break;
        case PickupKind::Health:
            model = glm::scale(model, {0.58f, 0.48f, 0.58f});
            shader.set_mat4("uModel", model);
            shader.set_vec3("uColor", {0.95f, 0.28f, 0.30f});
            m_unitBox.draw();
            break;
        case PickupKind::Armor:
            model = glm::scale(model, {0.55f, 0.62f, 0.32f});
            shader.set_mat4("uModel", model);
            shader.set_vec3("uColor", {0.25f, 0.78f, 0.96f});
            m_unitBox.draw();
            break;
        case PickupKind::Ammo:
            model = glm::scale(model, {0.60f, 0.42f, 0.42f});
            shader.set_mat4("uModel", model);
            shader.set_vec3("uColor", {0.95f, 0.72f, 0.22f});
            m_unitBox.draw();
            break;
        }
    }

    // 6. Articulated Target / Rival NPCs
    m_whiteTex.bind(0);
    shader.set_vec2("uTexScale", {1.0f, 1.0f});
    for (const TargetActor& t : m_targets) {
        if (!t.alive) continue;
        const glm::vec3 feet = t.position - glm::vec3(0.0f, t.halfExtents.y, 0.0f);
        glm::mat4 base(1.0f);
        base = glm::translate(base, feet);
        base = glm::rotate(base, glm::radians(t.yawDeg), glm::vec3(0, 1, 0));

        const glm::vec3 shirt = glm::mix(t.shirtColor, glm::vec3(1.0f), t.hitFlash);
        const float swing = std::sin(t.walkPhase) * 28.0f;

        auto part = [&](const glm::mat4& local, const glm::vec3& size, const glm::vec3& col) {
            shader.set_mat4("uModel", glm::scale(local, size));
            shader.set_vec3("uColor", col);
            m_unitBox.draw();
        };

        part(glm::translate(base, {0, 0.98f, 0}), {0.52f, 0.68f, 0.28f}, shirt);
        part(glm::translate(base, {0, 1.54f, 0}), {0.38f, 0.38f, 0.38f}, {0.90f, 0.75f, 0.62f});
        part(glm::translate(base, {0, 1.56f, 0.18f}), {0.28f, 0.10f, 0.05f}, {0.12f, 0.12f, 0.15f});

        for (int s : {-1, 1}) {
            glm::mat4 leg = glm::translate(base, {s * 0.14f, 0.64f, 0});
            leg = glm::rotate(leg, glm::radians(s < 0 ? swing : -swing), glm::vec3(1, 0, 0));
            part(glm::translate(leg, {0, -0.32f, 0}), {0.20f, 0.64f, 0.22f}, t.pantsColor);

            glm::mat4 arm = glm::translate(base, {s * 0.36f, 1.24f, 0});
            if (t.isRival && t.alerted && s > 0) {
                arm = glm::rotate(arm, glm::radians(-85.0f), glm::vec3(1, 0, 0));
            } else {
                arm = glm::rotate(arm, glm::radians(s < 0 ? -swing : swing) * 0.8f, glm::vec3(1, 0, 0));
            }
            part(glm::translate(arm, {0, -0.26f, 0}), {0.16f, 0.56f, 0.18f}, shirt);
        }
    }

    // 7. Projectiles, Tracers & Particles
    for (const Projectile& pr : m_projectiles) {
        if (!pr.active) continue;
        glm::mat4 m(1.0f);
        m = glm::translate(m, pr.position);
        const float s = pr.isRocket ? 0.30f : 0.14f;
        m = glm::scale(m, glm::vec3(s));
        shader.set_mat4("uModel", m);
        shader.set_vec3("uColor", pr.color);
        m_unitSphere.draw();
    }

    for (const TracerBeam& tr : m_tracers) {
        const glm::vec3 diff = tr.end - tr.start;
        const float len = glm::length(diff);
        if (len < 0.05f) continue;
        const glm::vec3 mid = (tr.start + tr.end) * 0.5f;
        const glm::vec3 dir = diff / len;
        glm::vec3 up(0, 1, 0);
        if (std::abs(dir.y) > 0.98f) up = glm::vec3(1, 0, 0);
        const glm::vec3 right = glm::normalize(glm::cross(up, dir));
        const glm::vec3 realUp = glm::cross(dir, right);

        glm::mat4 rot(1.0f);
        rot[0] = glm::vec4(right, 0.0f);
        rot[1] = glm::vec4(realUp, 0.0f);
        rot[2] = glm::vec4(dir, 0.0f);

        glm::mat4 m = glm::translate(glm::mat4(1.0f), mid) * rot;
        m = glm::scale(m, {0.03f, 0.03f, len});
        shader.set_mat4("uModel", m);
        shader.set_vec3("uColor", tr.color);
        m_unitBox.draw();
    }

    for (const Particle& pt : m_particles) {
        const float ratio = std::clamp(pt.life / std::max(pt.maxLife, 0.01f), 0.0f, 1.0f);
        glm::mat4 m(1.0f);
        m = glm::translate(m, pt.position);
        m = glm::scale(m, glm::vec3(pt.size * ratio));
        shader.set_mat4("uModel", m);
        shader.set_vec3("uColor", pt.color);
        m_unitBox.draw();
    }
}
