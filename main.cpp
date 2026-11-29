#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <vector>
#include <string>
#include <array>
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
    int playerIndex;

    GameState() {
        playerIndex = 0; // Will change this when loading maps
    }
};

void drawObject(const SDLState &state, GameState &gs, GameObject &obj, float deltaTime);

struct Resources {
    const int ANIM_PLAYER_IDLE = 0;
    const int ANIM_PLAYER_RUN = 1;
    std::vector<Animation> animations;

    std::vector<SDL_Texture*> textures;
    SDL_Texture *idleTexture, *runTexture, *groundTexture, *grassTexture, *stoneTexture, *brickTexture;

    SDL_Texture* loadTexture(SDL_Renderer* renderer, const std::string &filepath) {
        SDL_Texture* texture = IMG_LoadTexture(renderer, filepath.c_str());
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        textures.push_back(texture);
        return texture;
    };

    void load(SDLState& state) {
        animations.resize(2);
        animations[ANIM_PLAYER_IDLE] = Animation(1, 1.0f);
        animations[ANIM_PLAYER_RUN] = Animation(2, 0.5f);

        idleTexture = loadTexture(state.renderer,   "assets/idle.png");
        runTexture = loadTexture(state.renderer,    "assets/run.png");
        groundTexture = loadTexture(state.renderer, "assets/tiles/ground.png");
        grassTexture = loadTexture(state.renderer,  "assets/tiles/grass.png");
        stoneTexture = loadTexture(state.renderer,  "assets/tiles/stone.png");
        brickTexture = loadTexture(state.renderer,  "assets/tiles/brick.png");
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
void checkCollision(const SDLState &state, GameState &gs, Resources &resources, GameObject &objA, GameObject &objB, float deltaTime);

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
    GameState gs;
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

                case SDL_EVENT_KEY_DOWN:
                {
                    if (event.key.key == SDLK_ESCAPE) {
                        running = false;
                    }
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

        // Perform drawing commands
        SDL_SetRenderDrawColor(state.renderer, gray.r, gray.g, gray.b, gray.a);
        SDL_RenderClear(state.renderer);

        // Draw all game objects
        for (auto &layer : gs.layers) {
            for (GameObject &obj : layer) {
                drawObject(state, gs, obj, deltaTime);
            }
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

void drawObject(const SDLState &state, GameState &gs, GameObject &obj, float deltaTime) {

    const float spriteSize = 32.0f;

    float srcX = obj.currentAnimation != -1 ? obj.animations[obj.currentAnimation].currentFrame() * spriteSize : 0.0f;

    SDL_FRect src = { .x = srcX, .y = 0, .w = spriteSize, .h = spriteSize };
    SDL_FRect dst = { .x = obj.position.x, .y = obj.position.y, .w = spriteSize, .h = spriteSize };

    SDL_FlipMode flipMode = obj.direction == -1.0f ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_RenderTextureRotated(state.renderer, obj.texture, &src, &dst, 0, nullptr, flipMode);
}

void update(const SDLState &state, GameState &gs, Resources &resources, GameObject &obj, float deltaTime) {
    
    if (obj.dynamic) {
        // Apply gravity to the player
        obj.velocity += glm::vec2(0.0f, 500.0f) * deltaTime;
    }

    if (obj.type == ObjectType::player) {
        
        float currentDirection = 0.0f;
        
        if (state.keys[SDL_SCANCODE_A]) {
            currentDirection += -1.0f;
        }
        
        if (state.keys[SDL_SCANCODE_D]) {
            currentDirection += 1.0f;
        } 
        
        if (currentDirection) {
            obj.direction = currentDirection;
        }
        
        switch (obj.data.player.state) {
            case PlayerState::idle: {
                if (currentDirection) {
                    obj.data.player.state = PlayerState::running;
                    obj.texture = resources.runTexture;
                    obj.currentAnimation = resources.ANIM_PLAYER_RUN;
                }
                else {
                    if (obj.velocity.x) {
                        const float factor = obj.velocity.x > 0 ? -1.0f : 1.0f;
                        float amount = factor * obj.acceleration.x * deltaTime;
                        if (std::abs(obj.velocity.x) < std::abs(amount)) {
                            obj.velocity.x = 0.0f;
                        }
                        else {
                            obj.velocity.x += amount;
                        }
                    }
                }
                break;
            }
            case PlayerState::running: {
                if (!currentDirection) {
                    obj.data.player.state = PlayerState::idle;
                    obj.texture = resources.idleTexture;
                    obj.currentAnimation = resources.ANIM_PLAYER_IDLE;
                }
                break;
            }   
        }

        // Add acceleration to the velocity
        obj.velocity += currentDirection * obj.acceleration * deltaTime;
        if (std::abs(obj.velocity.x) > obj.maxSpeedX) {
            obj.velocity.x = currentDirection * obj.maxSpeedX;
        }
    }

    // Add velocity to the position
    obj.position += obj.velocity * deltaTime;

    // Handle collisions with level objects
    for (auto &layer : gs.layers) {
        for (GameObject &objB : layer) {
            if (&obj != &objB) {
                checkCollision(state, gs, resources, obj, objB, deltaTime);
            }
        }
    }
}

void collisionResponse(const SDLState &state, GameState &gs, Resources &resources, SDL_FRect rectA, SDL_FRect rectB, SDL_FRect intersection, GameObject &objA, GameObject &objB, float deltaTime) {

    if (objA.type == ObjectType::player) {
        switch (objB.type) {
            case ObjectType::level: {
                
                if (intersection.w < intersection.h) {
                    if (objA.velocity.x > 0) {              // Going to the right
                        objA.position.x -= intersection.w;     // Move the player back to the left by the width of the intersection
                    } else if (objA.velocity.x < 0) {   // Going to the left
                        objA.position.x += intersection.w;     // Move the player back to the right by the width of the intersection
                    }
                    objA.velocity.x = 0;
                } else if (intersection.h < intersection.w) {
                    // Vertical collision
                    if (objA.velocity.y > 0) {
                        objA.position.y -= intersection.h; // Move the player back up by the height of the intersection
                    } else if (objA.velocity.y < 0) {
                        objA.position.y += intersection.h; // Move the player back down by the height of the intersection
                    }
                    objA.velocity.y = 0;
                }
                break;
            }
        }
    }
}

void checkCollision(const SDLState &state, GameState &gs, Resources &resources, GameObject &a, GameObject &b, float deltaTime) {
    
    SDL_FRect rectA {
        .x = a.position.x + a.collisionBox.x,
        .y = a.position.y + a.collisionBox.y,
        .w = a.collisionBox.w,
        .h = a.collisionBox.h
    };

    SDL_FRect rectB {
        .x = b.position.x, .y = b.position.y,
        .w = TILE_SIZE, .h = TILE_SIZE
    };

    SDL_FRect intersection { 0 };
    if (SDL_GetRectIntersectionFloat(&rectA, &rectB, &intersection)) {
        // Found intersection, resolve collision
        collisionResponse(state, gs, resources, rectA, rectB, intersection, a, b, deltaTime);
    }
}

void createTiles(const SDLState &state, GameState &gs, const Resources &resources) {

    /*
    1 - Ground
    2 - Stone
    3 - Enemy
    4 - Player
    5 - Grass
    6 - Brick
    */

    short map[MAP_ROWS][MAP_COLS] = {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    const auto createObject = [&state](int row, int col, SDL_Texture* texture, ObjectType type) {
        GameObject o;
        o.type = type;
        o.position = glm::vec2(col * TILE_SIZE, state.logicalHeight - (MAP_ROWS - row) * TILE_SIZE);
        o.texture = texture;
        o.collisionBox = { .x = 0.0f, .y = 0.0f, .w = TILE_SIZE, .h = TILE_SIZE };
        return o;
    };

    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            switch (map[row][col]) {
                case 1: // Ground
                {
                    GameObject o = createObject(row, col, resources.grassTexture, ObjectType::level);
                    gs.layers[LAYER_IDX_LEVEL].push_back(o);
                    break;
                }
                case 2: // Stone
                {
                    GameObject o = createObject(row, col, resources.stoneTexture, ObjectType::level);
                    gs.layers[LAYER_IDX_LEVEL].push_back(o);
                    break;
                }
                case 4: // Player
                {
                    // Create our player
                    GameObject player = createObject(row, col, resources.idleTexture, ObjectType::player);
                    player.data.player = PlayerData();
                    player.animations = resources.animations;
                    player.currentAnimation = resources.ANIM_PLAYER_IDLE;
                    player.acceleration = glm::vec2(300.0f, 0.0f);
                    player.maxSpeedX = 100.0f;
                    player.dynamic = true;
                    player.collisionBox = { .x = 8.0f, .y = 8.0f, .w = 16.0f, .h = 22.0f };
                    gs.layers[LAYER_IDX_CHARACTERS].push_back(player);
                    break;
                }
            }
        }
    }
}