#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <SDL3/SDL.h>
#include "animations.h"

enum class PlayerState
{
	idle, running, jumping
};

enum class SpitState {
    moving, colliding, inactive
};

struct PlayerData
{
	PlayerState state;
	float jumpBufferTimer;
	float slideTimer;
	bool jumpKeyHeld;
    Timer weaponTimer;

	PlayerData() : state(PlayerState::idle), jumpBufferTimer(0.0f), slideTimer(0.0f), jumpKeyHeld(false), weaponTimer(0.6f) {}
};

struct LevelData {};
struct EnemyData {};
struct SpitData {
    SpitState state;
    SpitData() : state(SpitState::moving) {
        
    } 
};

union ObjectData
{
	PlayerData player;
	LevelData level;
	EnemyData enemy;
	SpitData spit;
};

enum class ObjectType
{
	player, level, enemy, spit
};

struct GameObject
{
	ObjectType type;
	ObjectData data;
	glm::vec2 position, velocity, acceleration;
	bool contacts[4]; // Top, Right, Bottom, Left
	float direction;
	float maxSpeedX;
	std::vector<Animation> animations;
	int currentAnimation;
	SDL_Texture *texture;
	bool dynamic;
	bool grounded;
	SDL_FRect collider;
	float gravityFactor;

	GameObject() : data{ .level = LevelData() }, collider{ 0 }, contacts{false}
	{
		type = ObjectType::level;
		direction = 1;
		maxSpeedX = 0;
		position = velocity = acceleration = glm::vec2(0);
		currentAnimation = -1;
		texture = nullptr;
		dynamic = false;
		grounded = false;
		gravityFactor = 1;
	}
};