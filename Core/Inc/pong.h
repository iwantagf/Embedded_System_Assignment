#ifndef PONG_H
#define PONG_H

#include <stdint.h>

/* Screen & gameplay constants from RULES.md */
#define SCREEN_W        240
#define SCREEN_H        320

#define PADDLE_W        50
#define PADDLE_H        6
#define P2_Y            10
#define P1_Y            304

#define BALL_SIZE       8
#define BALL_INIT_VY    3.0f
#define BALL_MAX_VY     6.0f
#define BALL_SPEEDUP    1.05f
#define BALL_MAX_VX     3.0f
#define AI_MAX_SPEED    2.2f

#define WIN_SCORE       5
#define GAME_TICK_MS    20U
#define SCORED_WAIT_MS  1000U

typedef enum {
    STATE_MENU = 0,
    STATE_PLAYING,
    STATE_SCORED,
    STATE_GAME_OVER
} GameState_t;

typedef enum {
    MODE_2_PLAYER = 0,
    MODE_VS_AI
} GameMode_t;

/**
 * @brief Initialize double-buffered LCD layers and Pong game state (MENU).
 */
void Pong_Init(void);

/**
 * @brief Advance Pong state machine, paddles, ball physics, collisions, and scoring.
 */
void Game_Update(void);

/**
 * @brief Render current frame into the hidden SDRAM buffer and swap on VBlank.
 */
void Game_Draw(void);

#endif /* PONG_H */
