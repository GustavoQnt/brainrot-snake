#include <SDL2/SDL.h>
#include <stdio.h>
#include "game.h"
#include "render.h"
#include "audio.h"

#define FPS 20

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    RenderContext rc = {0};
    if (render_init(&rc) < 0) {
        fprintf(stderr, "Failed to initialize renderer\n");
        return 1;
    }

    AudioContext ac = {0};
    if (audio_init(&ac) < 0) {
        fprintf(stderr, "Warning: Audio init failed, continuing without sound\n");
    }

    Game game = {0};
    game_init(&game);
    game.state = STATE_TITLE;

    int running = 1;
    Uint32 frame_start;
    int frame_time;
    int frame_delay = 1000 / FPS;
    int brainrot_sfx_cooldown = 0;

    while (running) {
        frame_start = SDL_GetTicks();

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = 0;
            }
            if (e.type == SDL_KEYDOWN) {
                SDL_Keycode key = e.key.keysym.sym;

                if (key == SDLK_ESCAPE) {
                    if (game.state == STATE_GAMEOVER || game.state == STATE_TITLE)
                        running = 0;
                }

                switch (game.state) {
                case STATE_TITLE:
                    if (key == SDLK_RETURN || key == SDLK_SPACE) {
                        game_reset(&game);
                    }
                    break;

                case STATE_PLAYING:
                    if (key == SDLK_UP || key == SDLK_w)
                        game_change_dir(&game, DIR_UP);
                    else if (key == SDLK_DOWN || key == SDLK_s)
                        game_change_dir(&game, DIR_DOWN);
                    else if (key == SDLK_LEFT || key == SDLK_a)
                        game_change_dir(&game, DIR_LEFT);
                    else if (key == SDLK_RIGHT || key == SDLK_d)
                        game_change_dir(&game, DIR_RIGHT);
                    break;

                case STATE_GAMEOVER:
                    if (key == SDLK_RETURN || key == SDLK_SPACE) {
                        game_reset(&game);
                    }
                    break;
                }
            }
        }

        // Track previous state for audio triggers
        int prev_score = game.score;
        int prev_lives = game.lives;
        GameState prev_state = game.state;
        PowerupType prev_powerup = game.brainrot.active_powerup;
        int prev_phrase_timer = game.brainrot.phrase_timer;

        game_update(&game);

        // Audio triggers
        if (game.score > prev_score) {
            audio_play_eat(&ac);
            audio_play_brainrot(&ac);
            brainrot_sfx_cooldown = 8;
        }
        if (game.lives < prev_lives) audio_play_hurt(&ac);
        if (game.state == STATE_GAMEOVER && prev_state != STATE_GAMEOVER) audio_play_die(&ac);
        if (game.brainrot.active_powerup != POWERUP_NONE && prev_powerup == POWERUP_NONE) {
            audio_play_powerup(&ac);
            audio_play_brainrot(&ac);
            brainrot_sfx_cooldown = 10;
        }
        if (game.brainrot.phrase_timer > 0 && prev_phrase_timer <= 0) {
            audio_play_brainrot(&ac);
            brainrot_sfx_cooldown = 12;
        }
        if (brainrot_sfx_cooldown > 0) brainrot_sfx_cooldown--;
        if (game.brainrot.phrase_timer > 0 && brainrot_sfx_cooldown == 0) {
            audio_play_brainrot(&ac);
            brainrot_sfx_cooldown = 20;
        }
        audio_update(&ac);

        // Render
        switch (game.state) {
        case STATE_TITLE:    render_title(&rc); break;
        case STATE_PLAYING:  render_frame(&rc, &game); break;
        case STATE_GAMEOVER: render_gameover(&rc, &game); break;
        }

        // Frame rate control
        frame_time = SDL_GetTicks() - frame_start;
        if (frame_delay > frame_time) {
            SDL_Delay(frame_delay - frame_time);
        }
    }

    audio_cleanup(&ac);
    render_cleanup(&rc);
    return 0;
}
