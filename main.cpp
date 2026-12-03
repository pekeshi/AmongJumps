#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <vector>
#include <string>
#include <array>
#include <format>
#include "colors.h"
#include "gameobject.h"
using namespace std;

struct SDLState {
    SDL_Window* window;
    SDL_Renderer* renderer;
    int width, height, logicalWidth, logicalHeight;
    const bool* keys;

    SDLState() : keys(SDL_GetKeyboardState(nullptr)) {

    }
};

const size_t LAYER_IDX_LEVEL = 0;
const size_t LAYER_IDX_CHARACTERS = 1;
const int MAP_ROWS = 5;
const int MAP_COLS = 50;
const int TILE_SIZE = 32;

struct GameState {
    std::array<std::vector<GameObject>, 2> layers;
    std::vector<GameObject> backgroundTiles;
    std::vector<GameObject> foregroundTiles;
    std::vector<GameObject> spits;
    int playerIndex;
    SDL_FRect mapViewport; // The viewport for the map, used for camera movement
    float bg2Scroll, bg3Scroll, bg4Scroll;
    bool debugMode = false;

    GameState(const SDLState &state ) {
        playerIndex = -1; // Will change this when loading maps
        mapViewport = SDL_FRect { .x = 0, .y = 0, .w = static_cast<float>(state.logicalWidth), .h = static_cast<float>(state.logicalHeight) };
        bg2Scroll = bg3Scroll = bg4Scroll = 0.0f;
        debugMode = false;
    }

    GameObject &player() {
        return layers[LAYER_IDX_CHARACTERS][playerIndex];
    }
};

void drawObject(const SDLState &state, GameState &gs, GameObject &obj, float width, float height, float deltaTime);

struct Resources {
    const int ANIM_PLAYER_IDLE = 0;
    const int ANIM_PLAYER_RUN = 1;
    const int ANIM_PLAYER_SLIDE = 2;
    const int ANIM_PLAYER_SPIT = 3;
    const int ANIM_PLAYER_SLIDE_SPIT = 4;
    const int ANIM_PLAYER_RUN_SPIT = 5;
    std::vector<Animation> animations;
    const int ANIM_SPIT_MOVING = 0;
    const int ANIM_SPIT_SPLAT = 1;
    std::vector<Animation> spitAnimations;

    std::vector<SDL_Texture*> textures;
    SDL_Texture *idleTexture,
                *runTexture,
                *slideTexture,
                *groundTexture,
                *grassTexture,
                *fgGrassTexture,
                *stoneTexture,
                *brickTexture,
                *texBg1,
                *texBg2,
                *texBg3,
                *texBg4,
                *texSpit,
                *texSpitSplat,
                *spittingTexture,
                *slideSpittingTexture,
                *runSpittingTexture;

    SDL_Texture* loadTexture(SDL_Renderer* renderer, const std::string &filepath) {
        SDL_Texture* texture = IMG_LoadTexture(renderer, filepath.c_str());
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        textures.push_back(texture);
        return texture;
    };

    void load(SDLState& state) {
        animations.resize(6);
        animations[ANIM_PLAYER_IDLE]        = Animation(1, 1.0f);
        animations[ANIM_PLAYER_RUN]         = Animation(2, 0.5f);
		animations[ANIM_PLAYER_SLIDE]       = Animation(1, 1.0f);
        animations[ANIM_PLAYER_SPIT]        = Animation(5, 0.5f);
        animations[ANIM_PLAYER_SLIDE_SPIT]  = Animation(5, 0.5f);
        animations[ANIM_PLAYER_RUN_SPIT]    = Animation(4, 0.5f);
        spitAnimations.resize(2);
        spitAnimations[ANIM_SPIT_MOVING]    = Animation(1, 0.05f);
        spitAnimations[ANIM_SPIT_SPLAT]     = Animation(1, 0.15f);

        idleTexture     = loadTexture(state.renderer,       "assets/idle.png");
        runTexture      = loadTexture(state.renderer,       "assets/running.png");
        slideTexture    = loadTexture(state.renderer,       "assets/slide.png");
        groundTexture   = loadTexture(state.renderer,       "assets/tiles/ground.png");
        grassTexture    = loadTexture(state.renderer,       "assets/tiles/grass.png");
        fgGrassTexture  = loadTexture(state.renderer,       "assets/tiles/foregroundgrass.png");
        stoneTexture    = loadTexture(state.renderer,       "assets/tiles/stone.png");
        brickTexture    = loadTexture(state.renderer,       "assets/tiles/brick.png");
        texBg1          = loadTexture(state.renderer,       "assets/bg/bg_layer1.png");
        texBg2          = loadTexture(state.renderer,       "assets/bg/bg_layer2.png");
        texBg3          = loadTexture(state.renderer,       "assets/bg/bg_layer3.png");
        texBg4          = loadTexture(state.renderer,       "assets/bg/bg_layer4.png");
        texSpit         = loadTexture(state.renderer,       "assets/spit.png");
        texSpitSplat    = loadTexture(state.renderer,       "assets/spitsplat.png");
        spittingTexture = loadTexture(state.renderer,       "assets/spitting.png");
        slideSpittingTexture = loadTexture(state.renderer,  "assets/slidespitting.png");
        runSpittingTexture   = loadTexture(state.renderer,  "assets/runningspitting.png");

    }

    void unload() {
        for (SDL_Texture* texture : textures) {
            SDL_DestroyTexture(texture);
        }
    }
};

bool initialize(SDLState& state);
void cleanup(SDLState& state);
void drawObject(const SDLState &state, GameState &gs, GameObject &obj, float deltaTime);
void update(const SDLState &state, GameState &gs, Resources &resources, GameObject &obj, float deltaTime);
void createTiles(const SDLState &state, GameState &gs, const Resources &resources);
bool intersectAABB(const SDL_FRect &a, const SDL_FRect &b, glm::vec2 &overlap);
void collisionResponse(const SDLState &state, GameState &gs, Resources &res, GameObject &objA, GameObject &objB, glm::vec2 &tentativePos, glm::vec2 normal, glm::vec2 overlap, float deltaTime);
void checkCollision(const SDLState &state, GameState &gs, Resources &res, GameObject &a, GameObject &b, float deltaTime);
void handleKeyInput(const SDLState &state, GameState &gs, GameObject &obj, SDL_Scancode key, bool keyDown);
void drawParallaxBackground(SDL_Renderer* renderer, SDL_Texture* texture, float xVelocity, float &scrollPos, float scrollFactor, float deltaTime);

int main(int argc, char* argv[]) {

    SDLState state;
    state.width = 1600;
    state.height = 900;
    state.logicalWidth = 640;
    state.logicalHeight = 320;

    if (!initialize(state)) {
        return 1;
    }

    // Load resources
    Resources resources;
    resources.load(state);

    // Setup game data
    GameState gs(state);
    createTiles(state, gs, resources);

    uint64_t prevTime = SDL_GetTicks();

    bool running = true;

    while (running) {

        uint64_t nowTime = SDL_GetTicks();
        float deltaTime = (nowTime - prevTime) / 1000.0f; // Conversion to seconds 

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                {
                    running = false;
                    break;
                }
                case SDL_EVENT_WINDOW_RESIZED:
                {
                    state.width = event.window.data1;
                    state.height = event.window.data2;
                    break;
                }
                case SDL_EVENT_KEY_DOWN: {
                    if (event.key.key == SDLK_ESCAPE) {
                        running = false;
                    }
                    handleKeyInput(state, gs, gs.player(), event.key.scancode, true);
                    break;
                }
                case SDL_EVENT_KEY_UP: {
                    handleKeyInput(state, gs, gs.player(), event.key.scancode, false);
                    if (event.key.scancode == SDL_SCANCODE_F12) {
                        gs.debugMode = !gs.debugMode;
                    }
                    break;
                }
            }
        }

        // Update game objects
        for (auto &layer : gs.layers) {
            for (GameObject &obj : layer) {
                // Update the animations for the object
                update(state, gs, resources, obj, deltaTime);
                if (obj.currentAnimation != -1) {
                    obj.animations[obj.currentAnimation].step(deltaTime);
                }
            }
        }

        // Update the animations for the spits
        for (GameObject &spit : gs.spits) {
            update(state, gs, resources, spit, deltaTime);
            if (spit.currentAnimation != -1) {
                spit.animations[spit.currentAnimation].step(deltaTime);
            }
        }

        // Calculate viewport position
        gs.mapViewport.x = (gs.player().position.x + TILE_SIZE / 2.0f) - gs.mapViewport.w / 2.0f;

        // Perform drawing commands
        SDL_SetRenderDrawColor(state.renderer, gray.r, gray.g, gray.b, gray.a);
        SDL_RenderClear(state.renderer);

        // Draw background layers
        SDL_RenderTexture(state.renderer, resources.texBg1, nullptr, nullptr);
        drawParallaxBackground(state.renderer, resources.texBg4, gs.player().velocity.x, gs.bg4Scroll, 0.075f, deltaTime);
        drawParallaxBackground(state.renderer, resources.texBg3, gs.player().velocity.x, gs.bg3Scroll, 0.150f, deltaTime);
        drawParallaxBackground(state.renderer, resources.texBg2, gs.player().velocity.x, gs.bg2Scroll, 0.3f, deltaTime);
        
        // Draw background tiles
        for (GameObject &obj : gs.backgroundTiles) {
            SDL_FRect dst {
                .x = obj.position.x - gs.mapViewport.x, .y = obj.position.y - gs.mapViewport.y,
                .w = static_cast<float>(obj.texture->w), .h = static_cast<float>(obj.texture->h)
            };

            SDL_RenderTexture(state.renderer, obj.texture, nullptr, &dst);
        }
        
        // Draw all game objects
        for (auto &layer : gs.layers) {
            for (GameObject &obj : layer) {
                drawObject(state, gs, obj, TILE_SIZE, TILE_SIZE, deltaTime);
            }
        }

        // Draw all spits
        for (GameObject &spit : gs.spits) {
            drawObject(state, gs, spit, spit.collider.w, spit.collider.h, deltaTime);
        }

        // Draw foreground tiles
        for (GameObject &obj : gs.foregroundTiles) {
            SDL_FRect dst {
                .x = obj.position.x - gs.mapViewport.x, .y = obj.position.y - gs.mapViewport.y,
                .w = static_cast<float>(obj.texture->w), .h = static_cast<float>(obj.texture->h)
            };

            SDL_RenderTexture(state.renderer, obj.texture, nullptr, &dst);
        }
        
        SDL_RenderPresent(state.renderer);
        prevTime = nowTime;
    }

    resources.unload();
    cleanup(state);
    return 0;
}

bool initialize(SDLState& state) {

    bool initSuccess = true;
    
    if(!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << std::endl;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_Init error", SDL_GetError(), nullptr);
        initSuccess = false;
    }

    state.window = SDL_CreateWindow("SDL3 Window", state.width, state.height, SDL_WINDOW_RESIZABLE);

    if (!state.window) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << std::endl;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_CreateWindow error", SDL_GetError(), nullptr);
        cleanup(state);
        initSuccess = false;
    }

    state.renderer = SDL_CreateRenderer(state.window, nullptr);

    if (!state.renderer) {
        std::cerr << "SDL_CreateRenderer error: " << SDL_GetError() << std::endl;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_CreateRenderer error", SDL_GetError(), nullptr);
        cleanup(state);
        initSuccess = false;    
    }

    SDL_SetRenderVSync(state.renderer, 1);
    
    // Configure presentation
    SDL_SetRenderLogicalPresentation(state.renderer, state.logicalWidth, state.logicalHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    return initSuccess;
}

void cleanup(SDLState& state) {

    if (state.renderer) {
        SDL_DestroyRenderer(state.renderer);
        state.renderer = nullptr;
    }

    if (state.window) {
        SDL_DestroyWindow(state.window);
        state.window = nullptr;
    }

    SDL_Quit();
}

void drawObject(const SDLState &state, GameState &gs, GameObject &obj, float width, float height, float deltaTime) {

    float srcX = obj.currentAnimation != -1 ? obj.animations[obj.currentAnimation].currentFrame() * width : 0.0f;

    SDL_FRect src = { .x = srcX, .y = 0, .w = width, .h = height };
    SDL_FRect dst = { .x = obj.position.x - gs.mapViewport.x, .y = obj.position.y - gs.mapViewport.y, .w = width, .h = height };

    SDL_FlipMode flipMode = obj.direction == -1.0f ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_RenderTextureRotated(state.renderer, obj.texture, &src, &dst, 0, nullptr, flipMode);

    if (gs.debugMode) {
        SDL_SetRenderDrawColor(state.renderer, white.r, white.g, white.b, white.a);
        SDL_RenderDebugText(state.renderer, 5, 5, std::format("State: {}, Bullets: {}, Grounded: {}", static_cast<int>(gs.player().data.player.state), gs.spits.size(), gs.player().grounded).c_str());

        SDL_FRect rectA {
            .x = obj.position.x + obj.collider.x - gs.mapViewport.x,
            .y = obj.position.y + obj.collider.y - gs.mapViewport.y,
            .w = obj.collider.w,
            .h = obj.collider.h
        };

        // Draw player collider
        SDL_FRect playerCollider {
            .x = gs.player().position.x + gs.player().collider.x - gs.mapViewport.x,
            .y = gs.player().position.y + gs.player().collider.y - gs.mapViewport.y,
            .w = gs.player().collider.w,
            .h = gs.player().collider.h
        };

        SDL_SetRenderDrawBlendMode(state.renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(state.renderer, red.r, red.g, red.b, red.a);
        SDL_RenderFillRect(state.renderer, &rectA);
        SDL_SetRenderDrawBlendMode(state.renderer, SDL_BLENDMODE_NONE);
    }
}

void update(const SDLState &state, GameState &gs, Resources &res, GameObject &obj, float deltaTime)
{
	float currentDirection = 0;
	if (obj.type == ObjectType::player)
	{
		if (state.keys[SDL_SCANCODE_A])
		{
			currentDirection += -1;
		}
		if (state.keys[SDL_SCANCODE_D])
		{
			currentDirection += 1;
		}

		const bool reversing = obj.grounded && currentDirection != 0.0f && obj.velocity.x * currentDirection < 0.0f;
		if (reversing)
		{
			obj.data.player.slideTimer = 0.45f;
		}
		else if (obj.data.player.slideTimer > 0.0f)
		{
			obj.data.player.slideTimer = std::max(0.0f, obj.data.player.slideTimer - deltaTime);
		}

        Timer &weaponTimer = obj.data.player.weaponTimer;
        weaponTimer.step(deltaTime); 

        const auto handleSpitting = [&state, &gs, &res, &obj, &weaponTimer](SDL_Texture *tex, SDL_Texture *spitTex, int animIndex, int spitAnimIndex) {
            if (state.keys[SDL_SCANCODE_SPACE]) {
                
                // Set spitting texture and animation
                obj.texture = spitTex;
                obj.currentAnimation = spitAnimIndex;
                if (weaponTimer.isTimeout()) {
                    weaponTimer.reset();
                    GameObject spit;
                    spit.type = ObjectType::spit;
                    spit.direction = gs.player().direction;
                    spit.texture = res.texSpit;
                    spit.currentAnimation = res.ANIM_SPIT_MOVING;
                    spit.collider = SDL_FRect { .x = 0, .y = 0, .w = static_cast<float>(res.texSpit->w), .h = static_cast<float>(res.texSpit->h) };
                    spit.velocity = glm::vec2(obj.velocity.x + 600.0f * obj.direction, 0.0f);
                    spit.dynamic = true;
                    spit.gravityFactor = 2.0f;
                    spit.animations = res.spitAnimations;
                    // Adjust bullet position to be at the player's mouth
                    const float left = 0.0f;
                    const float right = 2.0f;
                    const float t = (obj.direction + 1) / 2.0f; // Returns a value between 0 and 1 based on the direction
                    const float xOffset = left + right * t;
                    spit.position = glm::vec2(obj.position.x + xOffset, obj.position.y + TILE_SIZE / 2.0f - 10);
                    gs.spits.push_back(spit);
                }
            } else {
                // Reset to normal texture and animation if not spitting
                obj.texture = tex;
                obj.currentAnimation = animIndex;
            }
        };

		switch (obj.data.player.state)
		{
			case PlayerState::idle:
			{
				// switching to running state
				if (currentDirection)
				{
					obj.data.player.state = PlayerState::running;
					obj.texture = res.runTexture;
					obj.currentAnimation = res.ANIM_PLAYER_RUN;
				}
				else
				{
					// decelerate
					if (obj.velocity.x)
					{
						const float factor = obj.velocity.x > 0 ? -1.5f : 1.5f;
						float amount = factor * obj.acceleration.x * deltaTime;
						if (std::abs(obj.velocity.x) < std::abs(amount))
						{
							obj.velocity.x = 0;
						}
						else
						{
							obj.velocity.x += amount;
						}
					}
				}

                handleSpitting(res.idleTexture, res.spittingTexture, res.ANIM_PLAYER_IDLE, res.ANIM_PLAYER_SPIT);
				break;
			}
			case PlayerState::running:
			{
				// switching to idle state
				if (!currentDirection)
				{
                    obj.data.player.state = PlayerState::idle;
				}

                // Moving in the opposite direction of velocity, sliding
                if (obj.velocity.x * obj.direction < 0 && obj.grounded) {
                    handleSpitting(res.slideTexture, res.slideSpittingTexture, res.ANIM_PLAYER_SLIDE, res.ANIM_PLAYER_SLIDE_SPIT);
                } else {
                    handleSpitting(res.runTexture, res.runSpittingTexture, res.ANIM_PLAYER_RUN, res.ANIM_PLAYER_RUN_SPIT);
                }

				break;
			}
			case PlayerState::jumping:
			{
                handleSpitting(res.runTexture, res.runSpittingTexture, res.ANIM_PLAYER_RUN, res.ANIM_PLAYER_RUN_SPIT);
                break;
			}
		}
	}

	if (currentDirection)
	{
		obj.direction = currentDirection;
	}

	// physics and collision detection
    // add acceleration to player velocity
    if (obj.type == ObjectType::player)
	{
        obj.velocity += currentDirection * obj.acceleration * deltaTime;
        if (std::abs(obj.velocity.x) > obj.maxSpeedX)
        {
            obj.velocity.x = currentDirection * obj.maxSpeedX;
        }
	}

	// apply gravity
	if (obj.dynamic)
	{
		obj.velocity += glm::vec2(0, 500) * deltaTime * obj.gravityFactor;
	}

	// handle collisions
	glm::vec2 tentativePos = obj.position;
	bool contacts[4]{ false }; // top, right, bottom, left

	for (int axis = 0; axis < 2 && obj.dynamic; ++axis)
	{
		// integrate velocity per axis
		tentativePos[axis] += obj.velocity[axis] * deltaTime;

		for (auto &layer : gs.layers)
		{
			for (GameObject &objB : layer)
			{
				if (&obj != &objB && objB.collider.w > 0 && objB.collider.h > 0)
				{
					SDL_FRect rectA{
						.x = tentativePos.x + obj.collider.x,
						.y = tentativePos.y + obj.collider.y,
						.w = obj.collider.w,
						.h = obj.collider.h
					};
					SDL_FRect rectB{
						.x = objB.position.x + objB.collider.x,
						.y = objB.position.y + objB.collider.y,
						.w = objB.collider.w,
						.h = objB.collider.h
					};

					glm::vec2 overlap;
					if (intersectAABB(rectA, rectB, overlap))
					{
						glm::vec2 normal{ 0 };
						if (axis == 0) // Horizontal collision
						{
							if (obj.position.x + obj.collider.x + obj.collider.w <=
								objB.position.x + objB.collider.x) // right
							{
								normal = glm::vec2(-1, 0);
								contacts[1] = true;
							}
							else if (obj.position.x + obj.collider.x >=
								objB.position.x + objB.collider.x + objB.collider.w) // left
							{
								normal = glm::vec2(1, 0);
								contacts[3] = true;
							}
						}
						else if (axis == 1) // Vertical collision
						{
							if (obj.position.y + obj.collider.y + obj.collider.h <=
								objB.position.y + objB.collider.y) // down
							{
								normal = glm::vec2(0, -1);
								contacts[2] = true;
							}
							else if (obj.position.y + obj.collider.y >=
								objB.position.y + objB.collider.y + objB.collider.h) // up
							{
								normal = glm::vec2(0, 1);
								contacts[0] = true;
							}
						}
						collisionResponse(state, gs, res, obj, objB, tentativePos, normal, overlap, deltaTime);
					}
				}
			}
		}
	}

	obj.grounded = contacts[2];
	if (contacts[2] && !obj.contacts[2])
	{
		// landed event
		if (obj.type == ObjectType::player)
		{
			// reset jump state
			obj.data.player.state = currentDirection ? PlayerState::running : PlayerState::idle;
			obj.texture = currentDirection ? res.runTexture : res.idleTexture;
			obj.currentAnimation = currentDirection ? res.ANIM_PLAYER_RUN : res.ANIM_PLAYER_IDLE;
		}
	}
	else if (!contacts[2] && obj.contacts[2])
	{
		// leave ground event
	}
	// update object's contacts
	for (int i = 0; i < 4; i++)
	{
		obj.contacts[i] = contacts[i];
	}

	if (obj.type == ObjectType::player)
	{
		if (obj.grounded && obj.data.player.jumpBufferTimer > 0.0f)
		{
			obj.velocity.y = -200.0f;
			obj.grounded = false;
			obj.contacts[2] = false;
			obj.data.player.state = PlayerState::jumping;
			obj.data.player.jumpBufferTimer = 0.0f;
		}
		else if (obj.data.player.jumpBufferTimer > 0.0f)
		{
			obj.data.player.jumpBufferTimer -= deltaTime;
			if (obj.data.player.jumpBufferTimer < 0.0f)
			{
				obj.data.player.jumpBufferTimer = 0.0f;
			}
		}
	}

	// update position after collision checks
	obj.position = tentativePos;

	if (obj.type == ObjectType::player)
	{
        const bool isSpitting = state.keys[SDL_SCANCODE_SPACE];
        if (isSpitting && obj.data.player.state == PlayerState::idle)
        {
            obj.texture = res.spittingTexture;
            obj.currentAnimation = res.ANIM_PLAYER_SPIT;
        }
        else if (isSpitting && obj.data.player.state == PlayerState::running && obj.data.player.slideTimer > 0.0f)
        {
            obj.texture = res.slideSpittingTexture;
            obj.currentAnimation = res.ANIM_PLAYER_SLIDE_SPIT;
        }
        else if (isSpitting && obj.data.player.state != PlayerState::idle)
        {
            obj.texture = res.runSpittingTexture;
            obj.currentAnimation = res.ANIM_PLAYER_RUN_SPIT;
        }
        else if (obj.data.player.state != PlayerState::jumping && obj.data.player.slideTimer > 0.0f)
		{
			obj.texture = res.slideTexture;
			obj.currentAnimation = res.ANIM_PLAYER_SLIDE;
		}
		else if (obj.data.player.state == PlayerState::running)
		{
			obj.texture = res.runTexture;
			obj.currentAnimation = res.ANIM_PLAYER_RUN;
		}
		else
		{
			obj.texture = res.idleTexture;
			obj.currentAnimation = res.ANIM_PLAYER_IDLE;
		}
	}
}

void collisionResponse(const SDLState &state, GameState &gs, Resources &res, GameObject &objA, GameObject &objB, glm::vec2 &tentativePos, glm::vec2 normal, glm::vec2 overlap, float deltaTime)
{
	auto resolveCollision = [&objA, &tentativePos, &normal, &overlap]()
	{
		tentativePos += normal * overlap;
	};

	auto clearVelocity = [&objA, &tentativePos, &normal, &overlap]()
	{
		if (normal.x != 0)
		{
			objA.velocity.x = 0;
		}
		else if (normal.y != 0)
		{
			objA.velocity.y = 0;
		}
	};

	if (objA.type == ObjectType::player)
	{
		if (objB.type == ObjectType::level)
		{
			clearVelocity();
			resolveCollision();
		}
	}
}

// void checkCollision(const SDLState &state, GameState &gs, Resources &resources, GameObject &a, GameObject &b, float deltaTime) {
    
//     SDL_FRect rectA {
//         .x = a.position.x + a.collider.x,
//         .y = a.position.y + a.collider.y,
//         .w = a.collider.w,
//         .h = a.collider.h
//     };

//     SDL_FRect rectB {
//         .x = b.position.x + b.collider.x,
//         .y = b.position.y + b.collider.y,
//         .w = b.collider.w,
//         .h = b.collider.h
//     };

//     SDL_FRect intersection { 0 };
//     if (SDL_GetRectIntersectionFloat(&rectA, &rectB, &intersection)) {
//         // Found intersection, resolve collision
//         collisionResponse(state, gs, resources, rectA, rectB, intersection, a, b, deltaTime);
//     }
// }

bool intersectAABB(const SDL_FRect &a, const SDL_FRect &b, glm::vec2 &overlap)
{
	const float minXA = a.x;
	const float maxXA = a.x + a.w;
	const float minYA = a.y;
	const float maxYA = a.y + a.h;
	const float minXB = b.x;
	const float maxXB = b.x + b.w;
	const float minYB = b.y;
	const float maxYB = b.y + b.h;

	if ((minXA < maxXB && maxXA > minXB) &&
		(minYA < maxYB && maxYA > minYB))
	{
		overlap.x = std::min(maxXA - minXB, maxXB - minXA);
		overlap.y = std::min(maxYA - minYB, maxYB - minYA);
		return true;
	}
	return false;
}

void createTiles(const SDLState &state, GameState &gs, const Resources &resources) {

    /*
    1 - Ground
    2 - Grass
    3 - Foreground Grass
    4 - Stone
    5 - Brick
    6 - Player
    */

    short map[MAP_ROWS][MAP_COLS] = {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        6, 0, 0, 4, 0, 0, 4, 4, 4, 0, 0, 0, 4, 4, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 4, 4, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2
    };

    short foreground[MAP_ROWS][MAP_COLS] = {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        3, 3, 0, 0, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    short background[MAP_ROWS][MAP_COLS] = {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 5, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    const auto loadMap = [&state, &gs, &resources](short layer[MAP_ROWS][MAP_COLS]) {
        const auto createObject = [&state](int row, int col, SDL_Texture* texture, ObjectType type) {
            GameObject o;
            o.type = type;
            o.position = glm::vec2(col * TILE_SIZE, state.logicalHeight - (MAP_ROWS - row) * TILE_SIZE);
            o.texture = texture;
            o.collider = { .x = 0.0f, .y = 0.0f, .w = TILE_SIZE, .h = TILE_SIZE };
            return o;
        };

        for (int row = 0; row < MAP_ROWS; ++row) {
            for (int col = 0; col < MAP_COLS; ++col) {
                switch (layer[row][col]) {
                    case 1: // Ground
                    {
                        GameObject o = createObject(row, col, resources.groundTexture, ObjectType::level);
                        gs.layers[LAYER_IDX_LEVEL].push_back(o);
                        break;
                    }
                    case 2: // Grass
                    {
                        GameObject o = createObject(row, col, resources.grassTexture, ObjectType::level);
                        gs.layers[LAYER_IDX_LEVEL].push_back(o);
                        break;
                    }
                    case 3: // Foreground grass
                    {
                        GameObject o = createObject(row, col, resources.fgGrassTexture, ObjectType::level);
                        gs.foregroundTiles.push_back(o);
                        break;
                    }
                    case 4: // Stone
                    {
                        GameObject o = createObject(row, col, resources.stoneTexture, ObjectType::level);
                        gs.layers[LAYER_IDX_LEVEL].push_back(o);
                        break;
                    }
                    case 5: // Brick
                    {
                        GameObject o = createObject(row, col, resources.brickTexture, ObjectType::level);
                        gs.backgroundTiles.push_back(o);
                        break;
                    }
                    case 6: // Player
                    {
                        // Create our player
                        GameObject player = createObject(row, col, resources.idleTexture, ObjectType::player);
                        player.data.player = PlayerData();
                        player.animations = resources.animations;
                        player.currentAnimation = resources.ANIM_PLAYER_IDLE;
                        player.acceleration = glm::vec2(300.0f, 0.0f);
                        player.maxSpeedX = 100.0f;
                        player.dynamic = true;
                        player.collider = { .x = 8.0f, .y = 10.0f, .w = 16.0f, .h = 20.0f };
                        gs.layers[LAYER_IDX_CHARACTERS].push_back(player);
                        gs.playerIndex = gs.layers[LAYER_IDX_CHARACTERS].size() - 1; // Store the index of the player in the characters layer
                        break;
                    }
                }
            }
        }
    };
    loadMap(map);
    loadMap(foreground);
    loadMap(background);
    assert(gs.playerIndex != -1 && "Player not found in the map!");
}

void handleKeyInput(const SDLState &state, GameState &gs, GameObject &obj,
	SDL_Scancode key, bool keyDown)
{
    if (obj.type == ObjectType::player && key == SDL_SCANCODE_W)
	{
		if (keyDown && !obj.data.player.jumpKeyHeld)
		{
			obj.data.player.jumpBufferTimer = 0.12f;
			obj.data.player.jumpKeyHeld = true;
		}
		else if (!keyDown)
		{
			obj.data.player.jumpKeyHeld = false;
		}
	}
}

void drawParallaxBackground(SDL_Renderer* renderer, SDL_Texture* texture, float xVelocity, float &scrollPos, float scrollFactor, float deltaTime) {
    scrollPos -= xVelocity * scrollFactor * deltaTime;

    if (scrollPos <= -texture->w) {
        scrollPos = 0;
    }

    SDL_FRect dst {
        .x = scrollPos,
        .y = 32,
        .w = texture->w * 2.0f,
        .h = static_cast<float>(texture->h)
    };

    SDL_RenderTextureTiled(renderer, texture, nullptr, 1, &dst);
}

