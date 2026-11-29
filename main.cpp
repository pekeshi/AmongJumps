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
    SDL_Texture *idleTexture, *runTexture;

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

        idleTexture = loadTexture(state.renderer, "assets/idle.png");
        runTexture = loadTexture(state.renderer, "assets/run.png");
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

    // Create our player
    GameObject player;
    player.type = ObjectType::player;
    player.data.player = PlayerData();
    player.texture = resources.idleTexture;
    player.animations = resources.animations;
    player.currentAnimation = resources.ANIM_PLAYER_IDLE;
    player.acceleration = glm::vec2(300.0f, 0.0f);
    player.maxSpeedX = 100.0f;
    gs.layers[LAYER_IDX_CHARACTERS].push_back(player);  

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

        // Add velocity to the position
        obj.position += obj.velocity * deltaTime;
    }
}