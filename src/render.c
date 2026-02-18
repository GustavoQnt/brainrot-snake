#include "render.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// Neon / Vaporwave colors
#define COL_BG          0x0A, 0x0A, 0x1A
#define COL_BORDER      0x44, 0x00, 0x88
#define COL_SNAKE       0x00, 0xFF, 0x88
#define COL_SNAKE_HEAD  0x00, 0xFF, 0xFF
#define COL_SNAKE_GOLD  0xFF, 0xD7, 0x00
#define COL_FOOD        0xFF, 0x00, 0xFF
#define COL_OBSTACLE    0xFF, 0x33, 0x33
#define COL_POWERUP_R   0xFF, 0xD7, 0x00
#define COL_POWERUP_S   0x00, 0xBF, 0xFF
#define COL_POWERUP_G   0xFF, 0x69, 0xB4
#define COL_TEXT        0xFF, 0xFF, 0xFF
#define COL_NEON_PINK   0xFF, 0x00, 0x88
#define COL_NEON_CYAN   0x00, 0xFF, 0xFF
#define COL_NEON_PURPLE 0xBB, 0x00, 0xFF
#define COL_NEON_GREEN  0x00, 0xFF, 0x44

static void draw_text(RenderContext *rc, TTF_Font *font, const char *text,
                      int x, int y, Uint8 r, Uint8 g, Uint8 b) {
    if (!text || !font) return;
    SDL_Color col = {r, g, b, 255};
    SDL_Surface *surf = TTF_RenderText_Solid(font, text, col);
    if (!surf) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(rc->renderer, surf);
    SDL_Rect dst = {x, y, surf->w, surf->h};
    SDL_RenderCopy(rc->renderer, tex, NULL, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

static void draw_text_centered(RenderContext *rc, TTF_Font *font, const char *text,
                               int cx, int y, Uint8 r, Uint8 g, Uint8 b) {
    if (!text || !font) return;
    int tw, th;
    TTF_SizeText(font, text, &tw, &th);
    draw_text(rc, font, text, cx - tw / 2, y, r, g, b);
}

static void draw_cell(SDL_Renderer *ren, int gx, int gy, Uint8 r, Uint8 g, Uint8 b) {
    SDL_SetRenderDrawColor(ren, r, g, b, 255);
    SDL_Rect rect = {FIELD_X + gx * CELL_SIZE + 1, FIELD_Y + gy * CELL_SIZE + 1,
                     CELL_SIZE - 2, CELL_SIZE - 2};
    SDL_RenderFillRect(ren, &rect);
}

// Draw sunglasses on head cell (pixel art style)
static void draw_sunglasses(SDL_Renderer *ren, int gx, int gy) {
    int bx = FIELD_X + gx * CELL_SIZE;
    int by = FIELD_Y + gy * CELL_SIZE;
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    // Left lens
    SDL_Rect l1 = {bx + 2, by + 6, 6, 4};
    SDL_RenderFillRect(ren, &l1);
    // Right lens
    SDL_Rect l2 = {bx + 12, by + 6, 6, 4};
    SDL_RenderFillRect(ren, &l2);
    // Bridge
    SDL_Rect br = {bx + 8, by + 7, 4, 2};
    SDL_RenderFillRect(ren, &br);
    // Reflection (white pixel)
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 200);
    SDL_Rect ref1 = {bx + 3, by + 7, 2, 1};
    SDL_RenderFillRect(ren, &ref1);
    SDL_Rect ref2 = {bx + 13, by + 7, 2, 1};
    SDL_RenderFillRect(ren, &ref2);
}

static void format_num(char *buf, int n) {
    if (n >= 1000000) sprintf(buf, "%.1fM", n / 1000000.0);
    else if (n >= 1000) sprintf(buf, "%.1fK", n / 1000.0);
    else sprintf(buf, "%d", n);
}

int render_init(RenderContext *rc) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return -1;
    }
    if (TTF_Init() < 0) {
        fprintf(stderr, "TTF_Init failed: %s\n", TTF_GetError());
        return -1;
    }

    rc->window = SDL_CreateWindow("SIGMA SNAKE - Brainrot Edition",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 480, 0);
    if (!rc->window) return -1;

    rc->renderer = SDL_CreateRenderer(rc->window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!rc->renderer) return -1;

    // Try to load font - check multiple paths
    const char *font_paths[] = {
        "assets/font.ttf",
        "../assets/font.ttf",
        "C:/Windows/Fonts/consola.ttf",   // Consolas (monospace, Windows)
        "C:/Windows/Fonts/cour.ttf",      // Courier New
        "C:/Windows/Fonts/lucon.ttf",     // Lucida Console
        NULL
    };

    rc->font_big = NULL;
    for (int i = 0; font_paths[i]; i++) {
        rc->font_big = TTF_OpenFont(font_paths[i], 28);
        if (rc->font_big) {
            rc->font_medium = TTF_OpenFont(font_paths[i], 18);
            rc->font_small = TTF_OpenFont(font_paths[i], 13);
            break;
        }
    }
    if (!rc->font_big) {
        fprintf(stderr, "Warning: No font found! Text won't render.\n");
    }

    return 0;
}

void render_cleanup(RenderContext *rc) {
    if (rc->font_big) TTF_CloseFont(rc->font_big);
    if (rc->font_medium) TTF_CloseFont(rc->font_medium);
    if (rc->font_small) TTF_CloseFont(rc->font_small);
    if (rc->renderer) SDL_DestroyRenderer(rc->renderer);
    if (rc->window) SDL_DestroyWindow(rc->window);
    TTF_Quit();
    SDL_Quit();
}

void render_title(RenderContext *rc) {
    SDL_SetRenderDrawColor(rc->renderer, COL_BG, 0xFF);
    SDL_RenderClear(rc->renderer);

    draw_text_centered(rc, rc->font_big, "SIGMA SNAKE", 320, 120, COL_NEON_CYAN);
    draw_text_centered(rc, rc->font_medium, "~ Brainrot Edition ~", 320, 160, COL_NEON_PINK);
    draw_text_centered(rc, rc->font_small, "W = Food    L = Obstacle    Be Sigma.", 320, 220, COL_TEXT);
    draw_text_centered(rc, rc->font_small, "Power-ups: RATIO / SKIBIDI / GYATT", 320, 245, COL_NEON_GREEN);
    draw_text_centered(rc, rc->font_medium, "Press ENTER to start", 320, 310, COL_TEXT);
    draw_text_centered(rc, rc->font_small, "Arrow keys or WASD to move", 320, 345, 0x88, 0x88, 0x88);
    draw_text_centered(rc, rc->font_small, "Only in Ohio...", 320, 420, COL_NEON_PURPLE);

    SDL_RenderPresent(rc->renderer);
}

void render_gameover(RenderContext *rc, Game *g) {
    Uint32 t = SDL_GetTicks();
    int pulse = (int)((sin((double)t * 0.02) + 1.0) * 60.0);
    SDL_SetRenderDrawColor(rc->renderer, 0x20 + pulse / 4, 0x00, 0x00 + pulse / 3, 0xFF);
    SDL_RenderClear(rc->renderer);

    // Persistent heavy shake while on game over.
    int sx = (rand() % 19) - 9;
    int sy = (rand() % 19) - 9;

    SDL_SetRenderDrawBlendMode(rc->renderer, SDL_BLENDMODE_BLEND);
    // Horizontal glitch bars.
    for (int i = 0; i < 18; i++) {
        SDL_Rect bar = {(rand() % 60) - 20, rand() % 480, 640 + (rand() % 80), 2 + (rand() % 7)};
        SDL_SetRenderDrawColor(rc->renderer,
            120 + (rand() % 136),
            rand() % 100,
            120 + (rand() % 136),
            45 + (rand() % 80));
        SDL_RenderFillRect(rc->renderer, &bar);
    }

    // Blocky RGB noise burst.
    for (int i = 0; i < 44; i++) {
        SDL_Rect n = {rand() % 640, rand() % 480, 6 + (rand() % 18), 4 + (rand() % 16)};
        int c = rand() % 3;
        if (c == 0) SDL_SetRenderDrawColor(rc->renderer, 255, 30, 30, 90);
        else if (c == 1) SDL_SetRenderDrawColor(rc->renderer, 40, 255, 255, 90);
        else SDL_SetRenderDrawColor(rc->renderer, 255, 30, 255, 90);
        SDL_RenderFillRect(rc->renderer, &n);
    }

    // Strong white flash pulse.
    if ((t / 80) % 3 == 0) {
        SDL_SetRenderDrawColor(rc->renderer, 255, 255, 255, 55);
        SDL_Rect flash = {0, 0, 640, 480};
        SDL_RenderFillRect(rc->renderer, &flash);
    }

    draw_text_centered(rc, rc->font_big, "GAME OVER", 320 + sx, 100 + sy, COL_OBSTACLE);
    if (g->gameover_phrase)
        draw_text_centered(rc, rc->font_medium, g->gameover_phrase, 320 + sx, 150 + sy, COL_NEON_PINK);

    char buf[64];
    sprintf(buf, "SIGMA SCORE: %d", g->score);
    draw_text_centered(rc, rc->font_medium, buf, 320, 220, COL_NEON_CYAN);

    char views[32], likes[32], comments[32];
    format_num(views, g->brainrot.fake_views);
    format_num(likes, g->brainrot.fake_likes);
    format_num(comments, g->brainrot.fake_comments);
    sprintf(buf, "Views: %s  Likes: %s  Comments: %s", views, likes, comments);
    draw_text_centered(rc, rc->font_small, buf, 320, 260, 0x88, 0x88, 0x88);

    if ((t / 140) % 2 == 0) {
        draw_text_centered(rc, rc->font_medium, "Press ENTER to try again", 320 + sx / 2, 330 + sy / 2, COL_TEXT);
    } else {
        draw_text_centered(rc, rc->font_medium, "Press ENTER to try again", 320 - sx / 2, 330 - sy / 2, COL_NEON_CYAN);
    }
    draw_text_centered(rc, rc->font_small, "Press ESC to quit", 320, 365, 0x88, 0x88, 0x88);

    SDL_RenderPresent(rc->renderer);
}

void render_frame(RenderContext *rc, Game *g) {
    // Shake offset
    int sx = 0, sy = 0;
    if (g->brainrot.shake_timer > 0) {
        sx = (rand() % 5) - 2;
        sy = (rand() % 5) - 2;
    }

    // Flash effect - alternate BG color
    if (g->brainrot.flash_timer > 0 && g->brainrot.flash_timer % 2 == 0) {
        SDL_SetRenderDrawColor(rc->renderer, 0x22, 0x00, 0x33, 0xFF);
    } else {
        SDL_SetRenderDrawColor(rc->renderer, COL_BG, 0xFF);
    }
    SDL_RenderClear(rc->renderer);

    // === Border ===
    SDL_SetRenderDrawColor(rc->renderer, COL_BORDER, 0xFF);
    SDL_Rect border = {FIELD_X - 2 + sx, FIELD_Y - 2 + sy,
                       GRID_COLS * CELL_SIZE + 4, GRID_ROWS * CELL_SIZE + 4};
    SDL_RenderDrawRect(rc->renderer, &border);
    border.x--; border.y--; border.w += 2; border.h += 2;
    SDL_RenderDrawRect(rc->renderer, &border);

    // === Grid dots (subtle) ===
    SDL_SetRenderDrawColor(rc->renderer, 0x15, 0x15, 0x25, 0xFF);
    for (int gy = 0; gy < GRID_ROWS; gy++) {
        for (int gx = 0; gx < GRID_COLS; gx++) {
            SDL_Rect dot = {FIELD_X + gx * CELL_SIZE + CELL_SIZE/2 - 1 + sx,
                           FIELD_Y + gy * CELL_SIZE + CELL_SIZE/2 - 1 + sy, 2, 2};
            SDL_RenderFillRect(rc->renderer, &dot);
        }
    }

    // === Food (W's) ===
    for (int i = 0; i < MAX_FOOD; i++) {
        if (g->food[i].active) {
            draw_cell(rc->renderer, g->food[i].pos.x, g->food[i].pos.y, COL_FOOD);
            draw_text(rc, rc->font_small, "W",
                FIELD_X + g->food[i].pos.x * CELL_SIZE + 3 + sx,
                FIELD_Y + g->food[i].pos.y * CELL_SIZE + 1 + sy,
                0xFF, 0xFF, 0xFF);
        }
    }

    // === Obstacles (L's) ===
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (g->obstacles[i].active) {
            draw_cell(rc->renderer, g->obstacles[i].pos.x, g->obstacles[i].pos.y, COL_OBSTACLE);
            draw_text(rc, rc->font_small, "L",
                FIELD_X + g->obstacles[i].pos.x * CELL_SIZE + 4 + sx,
                FIELD_Y + g->obstacles[i].pos.y * CELL_SIZE + 1 + sy,
                0xFF, 0xFF, 0xFF);
        }
    }

    // === Power-ups ===
    for (int i = 0; i < MAX_POWERUPS; i++) {
        if (g->powerups[i].active) {
            const char *label = "?";
            Uint8 pr, pg, pb;
            switch (g->powerups[i].type) {
                case POWERUP_RATIO:   label = "R"; pr = 0xFF; pg = 0xD7; pb = 0x00; break;
                case POWERUP_SKIBIDI: label = "S"; pr = 0x00; pg = 0xBF; pb = 0xFF; break;
                case POWERUP_GYATT:   label = "G"; pr = 0xFF; pg = 0x69; pb = 0xB4; break;
                default: pr = pg = pb = 0xFF; break;
            }
            draw_cell(rc->renderer, g->powerups[i].pos.x, g->powerups[i].pos.y, pr, pg, pb);
            // Pulsing effect
            if (g->frame_count % 8 < 4) {
                draw_text(rc, rc->font_small, label,
                    FIELD_X + g->powerups[i].pos.x * CELL_SIZE + 4 + sx,
                    FIELD_Y + g->powerups[i].pos.y * CELL_SIZE + 1 + sy,
                    0xFF, 0xFF, 0xFF);
            }
        }
    }

    // === Snake ===
    int is_gold = (g->brainrot.active_powerup == POWERUP_RATIO);
    for (int i = g->snake.length - 1; i >= 0; i--) {
        if (i == 0) {
            // Head
            if (is_gold) {
                draw_cell(rc->renderer, g->snake.body[i].x, g->snake.body[i].y, COL_SNAKE_GOLD);
            } else {
                draw_cell(rc->renderer, g->snake.body[i].x, g->snake.body[i].y, COL_SNAKE_HEAD);
            }
            draw_sunglasses(rc->renderer, g->snake.body[i].x + sx/CELL_SIZE,
                           g->snake.body[i].y + sy/CELL_SIZE);
        } else {
            if (is_gold) {
                draw_cell(rc->renderer, g->snake.body[i].x, g->snake.body[i].y, COL_SNAKE_GOLD);
            } else {
                // Gradient: brighter near head
                int bright = 255 - (i * 4);
                if (bright < 80) bright = 80;
                draw_cell(rc->renderer, g->snake.body[i].x, g->snake.body[i].y,
                         0, (Uint8)bright, 0x44);
            }
        }
    }

    // === HUD Top Bar ===
    SDL_SetRenderDrawColor(rc->renderer, 0x00, 0x00, 0x00, 0xCC);
    SDL_Rect topbar = {0, 0, 640, 44};
    SDL_RenderFillRect(rc->renderer, &topbar);

    // Lives
    char lives_buf[32];
    sprintf(lives_buf, "LIVES: %d", g->lives);
    draw_text(rc, rc->font_medium, lives_buf, 10, 10, COL_NEON_PINK);

    // Score
    char score_buf[64];
    sprintf(score_buf, "SIGMA SCORE: %d", g->score);
    draw_text_centered(rc, rc->font_medium, score_buf, 320, 10, COL_NEON_CYAN);

    // Combo
    if (g->brainrot.combo_streak > 1) {
        char combo_buf[32];
        sprintf(combo_buf, "STREAK: %d", g->brainrot.combo_streak);
        draw_text(rc, rc->font_small, combo_buf, 530, 14, COL_NEON_GREEN);
    }

    // Active powerup indicator
    if (g->brainrot.active_powerup != POWERUP_NONE) {
        const char *pname = "";
        Uint8 pr, pg2, pb;
        switch (g->brainrot.active_powerup) {
            case POWERUP_RATIO:   pname = "RATIO!"; pr = 0xFF; pg2 = 0xD7; pb = 0x00; break;
            case POWERUP_SKIBIDI: pname = "SKIBIDI!"; pr = 0x00; pg2 = 0xBF; pb = 0xFF; break;
            case POWERUP_GYATT:   pname = "GYATT!"; pr = 0xFF; pg2 = 0x69; pb = 0xB4; break;
            default: pr = pg2 = pb = 0xFF; break;
        }
        draw_text(rc, rc->font_small, pname, 530, 28, pr, pg2, pb);
    }

    // === Brainrot phrase (center overlay) ===
    if (g->brainrot.phrase_timer > 0 && g->brainrot.current_phrase) {
        // Background box
        int tw = 0, th = 0;
        if (rc->font_medium)
            TTF_SizeText(rc->font_medium, g->brainrot.current_phrase, &tw, &th);
        SDL_SetRenderDrawColor(rc->renderer, 0x00, 0x00, 0x00, 0xBB);
        SDL_Rect pbox = {320 - tw/2 - 10, 230 - 5, tw + 20, th + 10};
        SDL_RenderFillRect(rc->renderer, &pbox);

        // Alternate colors for fun
        Uint8 cr, cg, cb;
        if (g->brainrot.phrase_timer % 6 < 2) { cr = 0xFF; cg = 0x00; cb = 0xFF; }
        else if (g->brainrot.phrase_timer % 6 < 4) { cr = 0x00; cg = 0xFF; cb = 0xFF; }
        else { cr = 0xFF; cg = 0xFF; cb = 0x00; }

        draw_text_centered(rc, rc->font_medium, g->brainrot.current_phrase,
                          320 + sx, 230 + sy, cr, cg, cb);
    }

    // === Footer (TikTok style) ===
    SDL_SetRenderDrawColor(rc->renderer, 0x00, 0x00, 0x00, 0xCC);
    SDL_Rect footer = {0, 448, 640, 32};
    SDL_RenderFillRect(rc->renderer, &footer);

    char views[32], likes[32], comments[32], footer_buf[128];
    format_num(views, g->brainrot.fake_views);
    format_num(likes, g->brainrot.fake_likes);
    format_num(comments, g->brainrot.fake_comments);
    sprintf(footer_buf, "Views: %s   Likes: %s   Comments: %s", views, likes, comments);
    draw_text_centered(rc, rc->font_small, footer_buf, 320, 455, 0xAA, 0xAA, 0xAA);

    SDL_RenderPresent(rc->renderer);
}
