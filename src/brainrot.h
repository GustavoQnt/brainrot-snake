#ifndef BRAINROT_H
#define BRAINROT_H

#include <stdlib.h>
#include <time.h>

// Brainrot phrases on eating W
#define BRAINROT_PHRASE_COUNT 20
static const char *BRAINROT_PHRASES[BRAINROT_PHRASE_COUNT] = {
    "SIGMA GRINDSET",
    "YOU'RE SO OHIO",
    "FANUM TAX COLLECTED",
    "ONLY IN OHIO",
    "SKIBIDI TOILET APPROVED",
    "BRO IS LITERALLY RIZZING",
    "ALPHA WOLF BEHAVIOR",
    "ITALIAN BRAINROT ACTIVATED",
    "TRALALERO TRALALA",
    "BOMBARDIRO CROCODILO",
    "TUNG TUNG TUNG SAHUR",
    "LIRILI LARILA",
    "BRRR BRRRR PATAPIM",
    "MEWING STREAK ACTIVATED",
    "GEN Z MOMENT FR FR",
    "NO CAP ON GOD",
    "BASED AND REDPILLED",
    "CERTIFIED OHIO MOMENT",
    "GYATT LEVEL: INFINITE",
    "RIZZ GOD DETECTED"
};

// Game over phrases
#define GAMEOVER_PHRASE_COUNT 8
static const char *GAMEOVER_PHRASES[GAMEOVER_PHRASE_COUNT] = {
    "YOU TOOK AN L",
    "SKILL ISSUE FR FR",
    "RATIO + L + COPE",
    "BRO FELL OFF",
    "NOT SIGMA ENOUGH",
    "COPE AND SEETHE",
    "LITERALLY AN NPC",
    "OHIO CLAIMED YOU"
};

// Milestone phrases (every 100 points)
#define MILESTONE_PHRASE_COUNT 5
static const char *MILESTONE_PHRASES[MILESTONE_PHRASE_COUNT] = {
    "SIGMA LEVEL UP!",
    "ABSOLUTE RIZZ LORD!",
    "SKIBIDI CHAMPION!",
    "OHIO BOSS DEFEATED!",
    "MEWING MASTERY!"
};

// Power-up types
typedef enum {
    POWERUP_NONE = 0,
    POWERUP_RATIO,    // invincibility
    POWERUP_SKIBIDI,  // speed 2x
    POWERUP_GYATT     // grow 3x
} PowerupType;

typedef struct {
    const char *current_phrase;
    int phrase_timer;         // frames remaining to show phrase
    int combo_streak;
    int fake_views;
    int fake_likes;
    int fake_comments;
    PowerupType active_powerup;
    int powerup_timer;        // frames remaining for powerup
    int flash_timer;          // screen flash effect
    int shake_timer;          // screen shake effect
    int milestone_last;       // last milestone reached
} BrainrotState;

static inline void brainrot_init(BrainrotState *b) {
    b->current_phrase = NULL;
    b->phrase_timer = 0;
    b->combo_streak = 0;
    b->fake_views = 12000;
    b->fake_likes = 420;
    b->fake_comments = 69;
    b->active_powerup = POWERUP_NONE;
    b->powerup_timer = 0;
    b->flash_timer = 0;
    b->shake_timer = 0;
    b->milestone_last = 0;
}

static inline const char *brainrot_random_phrase(void) {
    return BRAINROT_PHRASES[rand() % BRAINROT_PHRASE_COUNT];
}

static inline const char *brainrot_gameover_phrase(void) {
    return GAMEOVER_PHRASES[rand() % GAMEOVER_PHRASE_COUNT];
}

static inline const char *brainrot_milestone_phrase(void) {
    return MILESTONE_PHRASES[rand() % MILESTONE_PHRASE_COUNT];
}

static inline void brainrot_on_eat(BrainrotState *b, int score) {
    b->combo_streak++;
    b->current_phrase = brainrot_random_phrase();
    b->phrase_timer = 60; // ~4 seconds at 15fps
    b->fake_views += rand() % 50000 + 1000;
    b->fake_likes += rand() % 5000 + 100;
    b->fake_comments += rand() % 500 + 10;
    b->flash_timer = 4;

    // Check milestone
    int milestone = (score / 100) * 100;
    if (milestone > b->milestone_last && milestone > 0) {
        b->milestone_last = milestone;
        b->current_phrase = brainrot_milestone_phrase();
        b->phrase_timer = 90;
        b->flash_timer = 10;
    }
}

static inline void brainrot_on_powerup(BrainrotState *b, PowerupType type) {
    b->active_powerup = type;
    b->powerup_timer = 75; // 5 seconds at 15fps
    b->flash_timer = 8;
    switch (type) {
        case POWERUP_RATIO:  b->current_phrase = "RATIO MODE ACTIVATED"; break;
        case POWERUP_SKIBIDI: b->current_phrase = "SKIBIDI SPEED BOOST"; break;
        case POWERUP_GYATT:  b->current_phrase = "GYATT GROWTH SURGE"; break;
        default: break;
    }
    b->phrase_timer = 60;
}

static inline void brainrot_update(BrainrotState *b) {
    if (b->phrase_timer > 0) b->phrase_timer--;
    if (b->flash_timer > 0) b->flash_timer--;
    if (b->shake_timer > 0) b->shake_timer--;
    if (b->powerup_timer > 0) {
        b->powerup_timer--;
        if (b->powerup_timer == 0) {
            b->active_powerup = POWERUP_NONE;
        }
    }
}

#endif
