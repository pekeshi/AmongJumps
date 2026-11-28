#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include "colors.h"
#include "shapes.h"
using namespace std;

struct SDLState {
    SDL_Window* window;
    SDL_Renderer* renderer;
};


bool Initialize(SDLState& state);

int main() {

    SDLState state;



    // Asset loading
    SDL_Texture* idleTexture = IMG_LoadTexture(state.renderer, "assets/idle.png");
    SDL_SetTextureScaleMode(idleTexture, SDL_SCALEMODE_NEAREST);

    bool running = true;

    while (running) {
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
                    width = event.window.data1;
                    height = event.window.data2;
                    break;
                }

                case SDL_EVENT_KEY_DOWN:
                {
                    if (event.key.key == SDLK_ESCAPE) {
                        running = false;
                    }
                }
            }
            SDL_SetRenderDrawColor(state.renderer, gray.r, gray.g, gray.b, gray.a);
            SDL_RenderClear(state.renderer);

            SDL_FRect src = { .x = 0, .y = 0, .w = 32, .h = 32 };
            SDL_FRect dst = { .x = 0, .y = 0, .w = 32, .h = 32 };

            SDL_RenderTexture(state.renderer, idleTexture, &src, &dst);

            SDL_RenderPresent(state.renderer);
        }
    }

    SDL_DestroyTexture(idleTexture);
    cleanup(state.window, state.renderer);
    return 0;
}

bool initialize(SDLState& state) {
    
    if(!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << std::endl;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_Init error", SDL_GetError(), nullptr);
        return 1;
    }

    int width = 800;
    int height = 640;

    state.window = SDL_CreateWindow("SDL3 Window", width, height, SDL_WINDOW_RESIZABLE);

    if (!state.window) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << std::endl;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_CreateWindow error", SDL_GetError(), nullptr);
        cleanup(state.window, state.renderer);
        return 1;
    }

    state.renderer = SDL_CreateRenderer(state.window, nullptr);

    if (!state.renderer) {
        std::cerr << "SDL_CreateRenderer error: " << SDL_GetError() << std::endl;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_CreateRenderer error", SDL_GetError(), nullptr);
        Cleanup(state.window, state.renderer);
        return 1;
    }
    
    // Configure presentation
    int logicalWidth = 800;
    int logicalHeight = 640;
    SDL_SetRenderLogicalPresentation(state.renderer, logicalWidth, logicalHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    return true;
}

void cleanup(SDL_Window* window, SDL_Renderer* renderer) {

    if (renderer) {
        SDL_DestroyRenderer(renderer);
    }

    if (window) {
        SDL_DestroyWindow(window);
    }

    SDL_Quit();
}