#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <vector>
#include <string>
#include "colors.h"
#include "animations.h"
using namespace std;

struct SDLState {
    SDL_Window* window;
    SDL_Renderer* renderer;
    int width, height, logicalWidth, logicalHeight;
};

bool initialize(SDLState& state);
void cleanup(SDLState& state);

struct Resources {
    const int ANIM_PLAYER_IDLE = 0;
    std::vector<Animation> animations;

    std::vector<SDL_Texture*> textures;
    SDL_Texture* idleTexture;

    SDL_Texture* loadTexture(SDL_Renderer* renderer, const std::string &filepath) {
        SDL_Texture* texture = IMG_LoadTexture(renderer, filepath.c_str());
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        textures.push_back(texture);
        return texture;
    };

    void load(SDLState& state) {
        animations.resize(2);
        animations[ANIM_PLAYER_IDLE] = Animation(4, 1.0f);

        idleTexture = loadTexture(state.renderer, "assets/idle.png");
    }

    void unload() {
        for (SDL_Texture* texture : textures) {
            SDL_DestroyTexture(texture);
        }
    }
};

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
    const bool* keys = SDL_GetKeyboardState(nullptr);
    float playerX = 0.0f;
    float playerY = 0.0f;
    const float floor = state.logicalHeight;
    uint64_t prevTime = SDL_GetTicks();
    bool flipHorizontal = false;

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

        // Handle movement
        if (keys[SDL_SCANCODE_W]) {
            playerY -= 100.0f * deltaTime;
        }
        if (keys[SDL_SCANCODE_A]) {
            playerX -= 100.0f * deltaTime;
            flipHorizontal = true;
        }
        if (keys[SDL_SCANCODE_S]) {
            playerY += 100.0f * deltaTime;
        }
        if (keys[SDL_SCANCODE_D]) {
            playerX += 100.0f * deltaTime;
            flipHorizontal = false;
        }

        SDL_SetRenderDrawColor(state.renderer, gray.r, gray.g, gray.b, gray.a);
        SDL_RenderClear(state.renderer);

        const float spriteSize = 32.0f;

        SDL_FRect src = { .x = 0, .y = 0, .w = spriteSize, .h = spriteSize };
        SDL_FRect dst = { .x = playerX, .y = playerY, .w = spriteSize, .h = spriteSize };

        SDL_RenderTextureRotated(state.renderer, resources.idleTexture, &src, &dst, 0, nullptr, (flipHorizontal) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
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