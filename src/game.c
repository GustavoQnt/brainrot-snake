#include "game.h"
#include <string.h>

static Vec2 random_free_cell(Game *g) {
    Vec2 pos;
    do {
        pos.x = rand() % GRID_COLS;
        pos.y = rand() % GRID_ROWS;
    } while (game_cell_occupied(g, pos.x, pos.y));
    return pos;
}

static void game_setup_round(Game *g) {
    memset(&g->snake, 0, sizeof(Snake));
    g->snake.length = 3;
    g->snake.dir = DIR_RIGHT;
    g->snake.next_dir = DIR_RIGHT;
    int start_x = GRID_COLS / 2;
    int start_y = GRID_ROWS / 2;
    for (int i = 0; i < 3; i++) {
        g->snake.body[i].x = start_x - i;
        g->snake.body[i].y = start_y;
    }

    g->base_speed = 4;  // move every 4 frames at 15fps
    g->move_timer = 0;
    g->frame_count = 0;
    g->state = STATE_PLAYING;
    g->gameover_phrase = NULL;

    memset(g->food, 0, sizeof(g->food));
    memset(g->obstacles, 0, sizeof(g->obstacles));
    memset(g->powerups, 0, sizeof(g->powerups));
    brainrot_init(&g->brainrot);

    // Initial spawns
    for (int i = 0; i < 3; i++) game_spawn_food(g);
    game_spawn_obstacle(g);
}

static void game_lose_life(Game *g) {
    g->lives--;
    if (g->lives <= 0) {
        g->state = STATE_GAMEOVER;
        g->gameover_phrase = brainrot_gameover_phrase();
        g->brainrot.shake_timer = 15;
        return;
    }

    // Keep overall progress and only reset the board for the next life.
    int keep_score = g->score;
    int keep_lives = g->lives;
    game_setup_round(g);
    g->score = keep_score;
    g->lives = keep_lives;
}

int game_cell_occupied(Game *g, int x, int y) {
    for (int i = 0; i < g->snake.length; i++) {
        if (g->snake.body[i].x == x && g->snake.body[i].y == y) return 1;
    }
    for (int i = 0; i < MAX_FOOD; i++) {
        if (g->food[i].active && g->food[i].pos.x == x && g->food[i].pos.y == y) return 1;
    }
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (g->obstacles[i].active && g->obstacles[i].pos.x == x && g->obstacles[i].pos.y == y) return 1;
    }
    for (int i = 0; i < MAX_POWERUPS; i++) {
        if (g->powerups[i].active && g->powerups[i].pos.x == x && g->powerups[i].pos.y == y) return 1;
    }
    return 0;
}

void game_spawn_food(Game *g) {
    for (int i = 0; i < MAX_FOOD; i++) {
        if (!g->food[i].active) {
            g->food[i].pos = random_free_cell(g);
            g->food[i].active = 1;
            return;
        }
    }
}

void game_spawn_obstacle(Game *g) {
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (!g->obstacles[i].active) {
            g->obstacles[i].pos = random_free_cell(g);
            g->obstacles[i].active = 1;
            return;
        }
    }
}

void game_spawn_powerup(Game *g) {
    for (int i = 0; i < MAX_POWERUPS; i++) {
        if (!g->powerups[i].active) {
            g->powerups[i].pos = random_free_cell(g);
            PowerupType types[] = {POWERUP_RATIO, POWERUP_SKIBIDI, POWERUP_GYATT};
            g->powerups[i].type = types[rand() % 3];
            g->powerups[i].active = 1;
            return;
        }
    }
}

void game_init(Game *g) {
    srand((unsigned)time(NULL));
    game_reset(g);
}

void game_reset(Game *g) {
    g->score = 0;
    g->lives = 3;
    game_setup_round(g);
}

void game_change_dir(Game *g, Direction dir) {
    // Prevent 180-degree turns
    if ((g->snake.dir == DIR_UP && dir == DIR_DOWN) ||
        (g->snake.dir == DIR_DOWN && dir == DIR_UP) ||
        (g->snake.dir == DIR_LEFT && dir == DIR_RIGHT) ||
        (g->snake.dir == DIR_RIGHT && dir == DIR_LEFT))
        return;
    g->snake.next_dir = dir;
}

void game_update(Game *g) {
    if (g->state != STATE_PLAYING) return;

    g->frame_count++;
    brainrot_update(&g->brainrot);

    // Speed calculation
    int speed = g->base_speed;
    if (g->brainrot.active_powerup == POWERUP_SKIBIDI) speed = 2;

    g->move_timer++;
    if (g->move_timer < speed) return;
    g->move_timer = 0;

    // Apply direction
    g->snake.dir = g->snake.next_dir;

    // Calculate new head position
    Vec2 new_head = g->snake.body[0];
    switch (g->snake.dir) {
        case DIR_UP:    new_head.y--; break;
        case DIR_DOWN:  new_head.y++; break;
        case DIR_LEFT:  new_head.x--; break;
        case DIR_RIGHT: new_head.x++; break;
    }

    // Classic snake behavior: always wrap around walls.
    if (new_head.x < 0) new_head.x = GRID_COLS - 1;
    if (new_head.x >= GRID_COLS) new_head.x = 0;
    if (new_head.y < 0) new_head.y = GRID_ROWS - 1;
    if (new_head.y >= GRID_ROWS) new_head.y = 0;

    // Self collision
    for (int i = 0; i < g->snake.length; i++) {
        if (g->snake.body[i].x == new_head.x && g->snake.body[i].y == new_head.y) {
            if (g->brainrot.active_powerup != POWERUP_RATIO) {
                game_lose_life(g);
                return;
            }
        }
    }

    // Obstacle collision
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (g->obstacles[i].active &&
            g->obstacles[i].pos.x == new_head.x &&
            g->obstacles[i].pos.y == new_head.y) {
            if (g->brainrot.active_powerup != POWERUP_RATIO) {
                game_lose_life(g);
                return;
            } else {
                g->obstacles[i].active = 0; // Destroy obstacle if invincible
            }
        }
    }

    // Move snake
    int grow = 0;

    // Check food collision
    for (int i = 0; i < MAX_FOOD; i++) {
        if (g->food[i].active &&
            g->food[i].pos.x == new_head.x &&
            g->food[i].pos.y == new_head.y) {
            g->food[i].active = 0;
            g->score += 10;
            grow = (g->brainrot.active_powerup == POWERUP_GYATT) ? 3 : 1;
            brainrot_on_eat(&g->brainrot, g->score);
            game_spawn_food(g);

            // More chaotic pacing.
            if (g->score % 40 == 0) game_spawn_obstacle(g);
            if (g->score % 60 == 0) game_spawn_powerup(g);
            break;
        }
    }

    // Check powerup collision
    for (int i = 0; i < MAX_POWERUPS; i++) {
        if (g->powerups[i].active &&
            g->powerups[i].pos.x == new_head.x &&
            g->powerups[i].pos.y == new_head.y) {
            brainrot_on_powerup(&g->brainrot, g->powerups[i].type);
            if (g->powerups[i].type == POWERUP_GYATT) grow = 3;
            g->powerups[i].active = 0;
            break;
        }
    }

    // Shift body
    int new_len = g->snake.length + grow;
    if (new_len > MAX_SNAKE) new_len = MAX_SNAKE;

    for (int i = new_len - 1; i > 0; i--) {
        if (i < g->snake.length) {
            g->snake.body[i] = g->snake.body[i - 1];
        } else {
            g->snake.body[i] = g->snake.body[g->snake.length - 1];
        }
    }
    g->snake.body[0] = new_head;
    g->snake.length = new_len;

    // Passive chaos over time.
    if (g->frame_count % 90 == 0 && (rand() % 100) < 45) {
        game_spawn_obstacle(g);
    }
    if (g->frame_count % 150 == 0 && (rand() % 100) < 30) {
        game_spawn_powerup(g);
    }
}
