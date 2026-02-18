#ifndef GAME_H
#define GAME_H

#include "brainrot.h"

#define GRID_COLS 28
#define GRID_ROWS 20
#define CELL_SIZE 20
#define FIELD_X 40
#define FIELD_Y 50
#define MAX_SNAKE 400
#define MAX_FOOD 5
#define MAX_OBSTACLES 8
#define MAX_POWERUPS 2

typedef enum { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT } Direction;
typedef enum { STATE_TITLE, STATE_PLAYING, STATE_GAMEOVER } GameState;

typedef struct { int x, y; } Vec2;

typedef struct {
    Vec2 body[MAX_SNAKE];
    int length;
    Direction dir;
    Direction next_dir;
} Snake;

typedef struct {
    Vec2 pos;
    int active;
} Food;

typedef struct {
    Vec2 pos;
    int active;
} Obstacle;

typedef struct {
    Vec2 pos;
    PowerupType type;
    int active;
} Powerup;

typedef struct {
    GameState state;
    Snake snake;
    Food food[MAX_FOOD];
    Obstacle obstacles[MAX_OBSTACLES];
    Powerup powerups[MAX_POWERUPS];
    BrainrotState brainrot;
    int score;
    int lives;
    int base_speed;      // base frames per move
    int move_timer;
    int frame_count;
    const char *gameover_phrase;
} Game;

void game_init(Game *g);
void game_reset(Game *g);
void game_update(Game *g);
void game_change_dir(Game *g, Direction dir);
void game_spawn_food(Game *g);
void game_spawn_obstacle(Game *g);
void game_spawn_powerup(Game *g);
int game_cell_occupied(Game *g, int x, int y);

#endif
