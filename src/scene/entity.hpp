#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

class Mesh;
class Texture2D;

enum class EntityKind {
    StaticBlock,
    SpinningCube,
    Collectible,
    BouncePad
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
