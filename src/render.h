#ifndef RENDER_H
#define RENDER_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "game.h"

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    TTF_Font *font_big;
    TTF_Font *font_medium;
    TTF_Font *font_small;
} RenderContext;

int render_init(RenderContext *rc);
void render_cleanup(RenderContext *rc);
void render_frame(RenderContext *rc, Game *g);
void render_title(RenderContext *rc);
void render_gameover(RenderContext *rc, Game *g);

#endif
