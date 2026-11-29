#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <SDL3/SDL.h>
#include "animations.h"

enum class PlayerState {
    idle,
    running,
    jumping,
};

struct PlayerData {
    PlayerState state;
    PlayerData() {
        state = PlayerState::idle;
    }
};

struct LevelData {};
struct EnemyData {};

union ObjectData {
    PlayerData player;
    LevelData level;
    EnemyData enemy;
};

enum class ObjectType {
    player,
    level,
    enemy
};

struct GameObject {
    ObjectType type;
    ObjectData data;
    glm::vec2 position, velocity, acceleration;
    float direction;
    float maxSpeedX;
    std::vector<Animation> animations;
    int currentAnimation;
    SDL_Texture* texture;
    bool dynamic;
    SDL_FRect collisionBox;

    GameObject() : data{.level = LevelData()}, collisionBox{0.0f, 0.0f, 32.0f, 32.0f} {
        type = ObjectType::level;
        direction = 1.0f;
        maxSpeedX = 0.0f;
        position = velocity = acceleration = glm::vec2(0.0f, 0.0f);
        currentAnimation = -1;
        texture = nullptr;
        dynamic = false;
    }
};