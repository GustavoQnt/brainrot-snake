#ifndef AUDIO_H
#define AUDIO_H

#ifdef NO_AUDIO

typedef struct { int initialized; } AudioContext;
static inline int audio_init(AudioContext *ac) { ac->initialized = 0; return -1; }
static inline void audio_play_eat(AudioContext *ac) { (void)ac; }
static inline void audio_play_die(AudioContext *ac) { (void)ac; }
static inline void audio_play_powerup(AudioContext *ac) { (void)ac; }
static inline void audio_play_hurt(AudioContext *ac) { (void)ac; }
static inline void audio_play_brainrot(AudioContext *ac) { (void)ac; }
static inline void audio_update(AudioContext *ac) { (void)ac; }
static inline void audio_cleanup(AudioContext *ac) { (void)ac; }

#else

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define AUDIO_MAX_BRAINROT 24
#define AUDIO_MAX_BGM 8
#define AUDIO_CH_EVENT 0
#define AUDIO_CH_BRAINROT 1
#define AUDIO_CH_DIE 2

typedef struct {
    Mix_Chunk *eat_sound;
    Mix_Chunk *die_sound;
    Mix_Chunk *powerup_sound;
    Mix_Chunk *hurt_sound;
    Mix_Chunk *brainrot_sound;
    Mix_Chunk *brainrot_clips[AUDIO_MAX_BRAINROT];
    int brainrot_count;
    Mix_Music *bgm_tracks[AUDIO_MAX_BGM];
    int bgm_count;
    int bgm_last_idx;
    int own_eat;
    int own_die;
    int own_powerup;
    int own_hurt;
    int own_brainrot;
    int initialized;
} AudioContext;

static Mix_Chunk *generate_beep(int freq, int duration_ms, int volume) {
    int sample_rate = 44100;
    int samples = (sample_rate * duration_ms) / 1000;
    int buf_size = samples * 2;
    Sint16 *buf = (Sint16 *)malloc(buf_size);
    if (!buf) return NULL;

    for (int i = 0; i < samples; i++) {
        double t = (double)i / sample_rate;
        double envelope = 1.0 - (double)i / samples;
        buf[i] = (Sint16)(sin(2.0 * M_PI * freq * t) * volume * envelope);
    }

    Mix_Chunk *chunk = (Mix_Chunk *)malloc(sizeof(Mix_Chunk));
    if (!chunk) { free(buf); return NULL; }
    chunk->allocated = 1;
    chunk->abuf = (Uint8 *)buf;
    chunk->alen = buf_size;
    chunk->volume = 64;
    return chunk;
}

static void audio_free_chunk(Mix_Chunk *chunk, int own_generated) {
    if (!chunk) return;
    if (own_generated) {
        free(chunk->abuf);
        free(chunk);
    } else {
        Mix_FreeChunk(chunk);
    }
}

static Mix_Chunk *audio_try_load_paths(const char *paths[]) {
    for (int i = 0; paths[i]; i++) {
        Mix_Chunk *c = Mix_LoadWAV(paths[i]);
        if (c) return c;
    }
    return NULL;
}

static void audio_add_brainrot_clip(AudioContext *ac, const char *paths[]) {
    if (ac->brainrot_count >= AUDIO_MAX_BRAINROT) return;
    Mix_Chunk *c = audio_try_load_paths(paths);
    if (!c) return;
    Mix_VolumeChunk(c, MIX_MAX_VOLUME / 2);
    ac->brainrot_clips[ac->brainrot_count++] = c;
}

static void audio_add_bgm_track(AudioContext *ac, const char *paths[]) {
    if (ac->bgm_count >= AUDIO_MAX_BGM) return;
    for (int i = 0; paths[i]; i++) {
        Mix_Music *m = Mix_LoadMUS(paths[i]);
        if (m) {
            ac->bgm_tracks[ac->bgm_count++] = m;
            return;
        }
    }
}

static void audio_start_next_bgm(AudioContext *ac) {
    if (!ac->initialized || ac->bgm_count == 0) return;
    int idx = rand() % ac->bgm_count;
    if (ac->bgm_count > 1 && idx == ac->bgm_last_idx) {
        idx = (idx + 1) % ac->bgm_count;
    }
    ac->bgm_last_idx = idx;
    Mix_PlayMusic(ac->bgm_tracks[idx], 0);
}

static int audio_init(AudioContext *ac) {
    ac->initialized = 0;
    ac->eat_sound = NULL;
    ac->die_sound = NULL;
    ac->powerup_sound = NULL;
    ac->hurt_sound = NULL;
    ac->brainrot_sound = NULL;
    ac->brainrot_count = 0;
    ac->bgm_count = 0;
    ac->bgm_last_idx = -1;
    ac->own_eat = 0;
    ac->own_die = 0;
    ac->own_powerup = 0;
    ac->own_hurt = 0;
    ac->own_brainrot = 0;
    for (int i = 0; i < AUDIO_MAX_BRAINROT; i++) ac->brainrot_clips[i] = NULL;
    for (int i = 0; i < AUDIO_MAX_BGM; i++) ac->bgm_tracks[i] = NULL;

    if (Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 2048) < 0) return -1;
    Mix_AllocateChannels(16);

    // Event-specific preferred clips from assets/audio.
    const char *eat_paths[] = {
        "assets/audio/gyyaaaaat.mp3",
        "../assets/audio/gyyaaaaat.mp3",
        "assets/audio/brainrot-cat.mp3",
        "../assets/audio/brainrot-cat.mp3",
        NULL
    };
    const char *powerup_paths[] = {
        "assets/audio/power-up-v2.mp3",
        "../assets/audio/power-up-v2.mp3",
        "assets/audio/brainrot-phonk.mp3",
        "../assets/audio/brainrot-phonk.mp3",
        NULL
    };
    const char *hurt_paths[] = {
        "assets/audio/noo-la-policia.mp3",
        "../assets/audio/noo-la-policia.mp3",
        "assets/audio/balerina-capuchina.mp3",
        "../assets/audio/balerina-capuchina.mp3",
        NULL
    };
    const char *die_paths[] = {
        "assets/audio/tung-tung-tung-tung-sahur.mp3",
        "../assets/audio/tung-tung-tung-tung-sahur.mp3",
        "assets/audio/sahur-song.mp3",
        "../assets/audio/sahur-song.mp3",
        NULL
    };

    ac->eat_sound = audio_try_load_paths(eat_paths);
    ac->powerup_sound = audio_try_load_paths(powerup_paths);
    ac->hurt_sound = audio_try_load_paths(hurt_paths);
    ac->die_sound = audio_try_load_paths(die_paths);

    // Brainrot pool used for frequent meme hits.
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/brainrot-cat.mp3", "../assets/audio/brainrot-cat.mp3", NULL});
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/brainrot-phonk.mp3", "../assets/audio/brainrot-phonk.mp3", NULL});
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/brainrot-ringtone.mp3", "../assets/audio/brainrot-ringtone.mp3", NULL});
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/drill-brainrot.mp3", "../assets/audio/drill-brainrot.mp3", NULL});
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/italian-brainrot-ringtone.mp3", "../assets/audio/italian-brainrot-ringtone.mp3", NULL});
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/ksi-thick-of-it-brainrot.mp3", "../assets/audio/ksi-thick-of-it-brainrot.mp3", NULL});
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/last-rizzmas-i-gave-u-my-gyatt.mp3", "../assets/audio/last-rizzmas-i-gave-u-my-gyatt.mp3", NULL});
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/tung-tung-tung-tung-sahur.mp3", "../assets/audio/tung-tung-tung-tung-sahur.mp3", NULL});
    audio_add_brainrot_clip(ac, (const char *[]){"assets/audio/sahur-song.mp3", "../assets/audio/sahur-song.mp3", NULL});

    // Low-volume BGM pool.
    audio_add_bgm_track(ac, (const char *[]){"assets/audio/thick-of-it-extra-brainrot.mp3", "../assets/audio/thick-of-it-extra-brainrot.mp3", NULL});
    audio_add_bgm_track(ac, (const char *[]){"assets/audio/sahur-song.mp3", "../assets/audio/sahur-song.mp3", NULL});
    audio_add_bgm_track(ac, (const char *[]){"assets/audio/last-rizzmas-i-gave-u-my-gyatt.mp3", "../assets/audio/last-rizzmas-i-gave-u-my-gyatt.mp3", NULL});
    audio_add_bgm_track(ac, (const char *[]){"assets/audio/ksi-thick-of-it-brainrot.mp3", "../assets/audio/ksi-thick-of-it-brainrot.mp3", NULL});
    audio_add_bgm_track(ac, (const char *[]){"assets/audio/drill-brainrot.mp3", "../assets/audio/drill-brainrot.mp3", NULL});

    // Beep fallback when files are missing.
    if (!ac->eat_sound) { ac->eat_sound = generate_beep(880, 80, 8000); ac->own_eat = 1; }
    if (!ac->die_sound) { ac->die_sound = generate_beep(200, 300, 10000); ac->own_die = 1; }
    if (!ac->powerup_sound) { ac->powerup_sound = generate_beep(1200, 150, 6000); ac->own_powerup = 1; }
    if (!ac->hurt_sound) { ac->hurt_sound = generate_beep(320, 120, 9000); ac->own_hurt = 1; }
    if (ac->brainrot_count == 0) {
        ac->brainrot_sound = generate_beep(1400, 60, 7000);
        ac->own_brainrot = 1;
    }

    if (ac->eat_sound) Mix_VolumeChunk(ac->eat_sound, MIX_MAX_VOLUME / 2);
    if (ac->die_sound) Mix_VolumeChunk(ac->die_sound, MIX_MAX_VOLUME / 2);
    if (ac->powerup_sound) Mix_VolumeChunk(ac->powerup_sound, MIX_MAX_VOLUME / 2);
    if (ac->hurt_sound) Mix_VolumeChunk(ac->hurt_sound, MIX_MAX_VOLUME / 2);
    if (ac->brainrot_sound) Mix_VolumeChunk(ac->brainrot_sound, MIX_MAX_VOLUME / 2);
    Mix_VolumeMusic(MIX_MAX_VOLUME / 8);

    ac->initialized = 1;
    audio_start_next_bgm(ac);
    return 0;
}

static void audio_update(AudioContext *ac) {
    if (!ac->initialized) return;
    if (ac->bgm_count > 0 && !Mix_PlayingMusic()) {
        audio_start_next_bgm(ac);
    }
}

static void audio_play_eat(AudioContext *ac) {
    if (!ac->initialized || !ac->eat_sound) return;
    if (!Mix_Playing(AUDIO_CH_EVENT)) {
        Mix_PlayChannelTimed(AUDIO_CH_EVENT, ac->eat_sound, 0, 450);
    }
}

static void audio_play_die(AudioContext *ac) {
    if (!ac->initialized || !ac->die_sound) return;
    Mix_HaltChannel(AUDIO_CH_EVENT);
    Mix_HaltChannel(AUDIO_CH_BRAINROT);
    Mix_PlayChannelTimed(AUDIO_CH_DIE, ac->die_sound, 0, 1800);
}

static void audio_play_powerup(AudioContext *ac) {
    if (!ac->initialized || !ac->powerup_sound) return;
    Mix_PlayChannelTimed(AUDIO_CH_EVENT, ac->powerup_sound, 0, 700);
}

static void audio_play_hurt(AudioContext *ac) {
    if (!ac->initialized || !ac->hurt_sound) return;
    Mix_PlayChannelTimed(AUDIO_CH_EVENT, ac->hurt_sound, 0, 750);
}

static void audio_play_brainrot(AudioContext *ac) {
    if (!ac->initialized) return;
    if (Mix_Playing(AUDIO_CH_BRAINROT)) return;
    if (ac->brainrot_count > 0) {
        int idx = rand() % ac->brainrot_count;
        Mix_PlayChannelTimed(AUDIO_CH_BRAINROT, ac->brainrot_clips[idx], 0, 1000);
    } else if (ac->brainrot_sound) {
        Mix_PlayChannelTimed(AUDIO_CH_BRAINROT, ac->brainrot_sound, 0, 180);
    }
}

static void audio_cleanup(AudioContext *ac) {
    audio_free_chunk(ac->eat_sound, ac->own_eat);
    audio_free_chunk(ac->die_sound, ac->own_die);
    audio_free_chunk(ac->powerup_sound, ac->own_powerup);
    audio_free_chunk(ac->hurt_sound, ac->own_hurt);
    audio_free_chunk(ac->brainrot_sound, ac->own_brainrot);
    for (int i = 0; i < ac->brainrot_count; i++) {
        Mix_FreeChunk(ac->brainrot_clips[i]);
    }
    for (int i = 0; i < ac->bgm_count; i++) {
        Mix_FreeMusic(ac->bgm_tracks[i]);
    }
    if (ac->initialized) Mix_CloseAudio();
}

#endif /* NO_AUDIO */
#endif /* AUDIO_H */
