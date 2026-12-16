#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

class Mesh;
class Texture2D;

enum class MapId : int {
    TestArena = 0,
    DowntownCity = 1
};

enum class EntityKind {
    StaticBlock,
    Ramp,
    SpinningCube,
    BouncePad
};

enum class PickupKind {
    Crystal,
    Cash,
    Health,
    Armor,
    Ammo
};

struct Entity {
    EntityKind kind = EntityKind::StaticBlock;
    glm::vec3 position{0.0f};
    glm::vec3 rotationDeg{0.0f};
    glm::vec3 scale{1.0f};
    glm::vec3 color{1.0f};
    glm::vec2 texScale{1.0f};

    const Mesh* mesh = nullptr;
    const Texture2D* texture = nullptr;

    bool solid = true;
    bool active = true;
    float baseY = 0.0f;
    float spinSpeedDeg = 0.0f;
    float bobAmplitude = 0.0f;
    float bobSpeed = 2.0f;
    float phaseOffset = 0.0f;
};

struct Pickup {
    PickupKind kind = PickupKind::Crystal;
    glm::vec3 position{0.0f};
    float baseY = 0.0f;
    float rotationDeg = 0.0f;
    float phase = 0.0f;
    int value = 100;
    bool active = true;
};

struct TargetActor {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    glm::vec3 halfExtents{0.35f, 0.90f, 0.35f};
    glm::vec3 patrolA{0.0f};
    glm::vec3 patrolB{0.0f};
    glm::vec3 shirtColor{0.85f, 0.28f, 0.24f};
    glm::vec3 pantsColor{0.18f, 0.20f, 0.25f};

    float yawDeg = 0.0f;
    float walkPhase = 0.0f;
    float moveSpeed = 2.5f;
    float hp = 100.0f;
    float maxHp = 100.0f;
    float hitFlash = 0.0f;
    float shootCooldown = 1.5f;
    float respawnTimer = 0.0f;
    int patrolDir = 1;
    bool isRival = false;
    bool alerted = false;
    bool alive = true;
};

struct Projectile {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    glm::vec3 color{1.0f, 0.6f, 0.2f};
    float life = 3.0f;
    float damage = 20.0f;
    float blastRadius = 0.0f;
    float impulse = 10.0f;
    bool isRocket = false;
    bool fromPlayer = true;
    bool active = true;
};

struct TracerBeam {
    glm::vec3 start{0.0f};
    glm::vec3 end{0.0f};
    glm::vec3 color{1.0f, 0.9f, 0.45f};
    float life = 0.08f;
    float maxLife = 0.08f;
};

struct Particle {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    glm::vec3 color{1.0f};
    float size = 0.14f;
    float life = 0.5f;
    float maxLife = 0.5f;
    float gravityScale = 1.0f;
};
