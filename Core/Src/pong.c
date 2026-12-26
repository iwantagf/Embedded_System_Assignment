#include "pong.h"
#include <stdbool.h>
#include <stdio.h>
#include "input.h"
#include "main.h"
#include "motor.h"

/* Menu button rectangles */
#define BTN_X           30U
#define BTN_W           180U
#define BTN_H           58U
#define BTN_2P_Y        125U
#define BTN_AI_Y        205U

/* Game state variables */
static GameState_t g_state       = STATE_MENU;
static GameMode_t  g_mode        = MODE_2_PLAYER;
static uint32_t    g_front_layer = 0U;

static float       g_p1x         = (float)(SCREEN_W - PADDLE_W) / 2.0f;
static float       g_p2x         = (float)(SCREEN_W - PADDLE_W) / 2.0f;
static float       g_bx          = (float)(SCREEN_W - BALL_SIZE) / 2.0f;
static float       g_by          = (float)(SCREEN_H - BALL_SIZE) / 2.0f;
static float       g_vx          = 1.2f;
static float       g_vy          = BALL_INIT_VY;

static uint8_t     g_score_p1    = 0U;
static uint8_t     g_score_p2    = 0U;
static uint8_t     g_last_scorer = 0U; /* 1 = P1, 2 = P2/AI */
static uint32_t    g_state_ts    = 0U;
static int         g_serve_dir   = 1;

static void reset_ball(int serve_towards_p1) {
    g_bx = (float)(SCREEN_W - BALL_SIZE) / 2.0f;
    g_by = (float)(SCREEN_H - BALL_SIZE) / 2.0f;
    g_vy = serve_towards_p1 ? BALL_INIT_VY : -BALL_INIT_VY;
    g_vx = (g_serve_dir > 0) ? 1.2f : -1.2f;
    g_serve_dir = -g_serve_dir;
}

static void start_match(GameMode_t mode) {
    g_mode        = mode;
    g_score_p1    = 0U;
    g_score_p2    = 0U;
    g_last_scorer = 0U;
    g_p1x         = (float)Paddle_ReadX(0);
    g_p2x         = (mode == MODE_2_PLAYER)
                  ? (float)Paddle_ReadX(1)
                  : ((float)(SCREEN_W - PADDLE_W) / 2.0f);
    reset_ball(1);
    g_state = STATE_PLAYING;
}

static bool point_in_rect(uint16_t px, uint16_t py,
                          uint16_t rx, uint16_t ry, uint16_t rw, uint16_t rh) {
    return (px >= rx) && (px <= (rx + rw)) && (py >= ry) && (py <= (ry + rh));
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

void Pong_Init(void) {
    /* Configure two ARGB8888 framebuffers in SDRAM for flicker-free double buffering */
    BSP_LCD_LayerDefaultInit(0U, LCD_FRAME_BUFFER);
    BSP_LCD_LayerDefaultInit(1U, LCD_FRAME_BUFFER + BUFFER_OFFSET);

    BSP_LCD_SelectLayer(0U);
    BSP_LCD_Clear(LCD_COLOR_BLACK);

    BSP_LCD_SelectLayer(1U);
    BSP_LCD_Clear(LCD_COLOR_BLACK);

    BSP_LCD_SetLayerVisible_NoReload(0U, ENABLE);
    BSP_LCD_SetLayerVisible_NoReload(1U, DISABLE);
    BSP_LCD_Relaod(LCD_RELOAD_IMMEDIATE);
    BSP_LCD_DisplayOn();

    g_front_layer = 0U;
    g_state       = STATE_MENU;
}

static void update_paddles(void) {
    /* Player 1 (bottom) always uses potentiometer 1 (PC3 / ADC1_IN13) */
    g_p1x = (float)Paddle_ReadX(0);

    if (g_mode == MODE_2_PLAYER) {
        /* Player 2 (top) uses potentiometer 2 (PA5 / ADC1_IN5) */
        g_p2x = (float)Paddle_ReadX(1);
    } else {
        /* AI paddle tracks ball center up to AI_MAX_SPEED px/tick (RULES.md) */
        float d = (g_bx + ((float)BALL_SIZE / 2.0f)) - (g_p2x + ((float)PADDLE_W / 2.0f));
        if (d > AI_MAX_SPEED) {
            d = AI_MAX_SPEED;
        } else if (d < -AI_MAX_SPEED) {
            d = -AI_MAX_SPEED;
        }
        g_p2x += d;
        if (g_p2x < 0.0f) {
            g_p2x = 0.0f;
        } else if (g_p2x > (float)(SCREEN_W - PADDLE_W)) {
            g_p2x = (float)(SCREEN_W - PADDLE_W);
        }
    }
}

void Game_Update(void) {
    TouchEvent_t touch = Input_GetTouch();

    switch (g_state) {
        case STATE_MENU:
            if (touch.just_pressed) {
                if (point_in_rect(touch.x, touch.y, BTN_X, BTN_2P_Y, BTN_W, BTN_H)) {
                    start_match(MODE_2_PLAYER);
                } else if (point_in_rect(touch.x, touch.y, BTN_X, BTN_AI_Y, BTN_W, BTN_H)) {
                    start_match(MODE_VS_AI);
                }
            }
            break;

        case STATE_PLAYING: {
            update_paddles();

            /* Move ball */
            g_bx += g_vx;
            g_by += g_vy;

            /* Bounce off left/right walls */
            if (g_bx <= 0.0f) {
                g_bx = 0.0f;
                g_vx = -g_vx;
            } else if (g_bx >= (float)(SCREEN_W - BALL_SIZE)) {
                g_bx = (float)(SCREEN_W - BALL_SIZE);
                g_vx = -g_vx;
            }

            /* Collision with bottom paddle (Player 1) when moving downward */
            if ((g_vy > 0.0f) &&
                ((g_by + (float)BALL_SIZE) >= (float)P1_Y) &&
                (g_by <= (float)(P1_Y + PADDLE_H)) &&
                ((g_bx + (float)BALL_SIZE) >= g_p1x) &&
                (g_bx <= (g_p1x + (float)PADDLE_W))) {

                float hit = ((g_bx + ((float)BALL_SIZE / 2.0f)) - (g_p1x + ((float)PADDLE_W / 2.0f)))
                          / ((float)PADDLE_W / 2.0f);
                if (hit > 1.0f)  { hit = 1.0f; }
                if (hit < -1.0f) { hit = -1.0f; }

                g_vy = -g_vy * BALL_SPEEDUP;
                if (g_vy < -BALL_MAX_VY) {
                    g_vy = -BALL_MAX_VY;
                }
                g_vx = hit * BALL_MAX_VX;
                g_by = (float)(P1_Y - BALL_SIZE);
                Motor_Buzz(0, 80U);
            }

            /* Collision with top paddle (Player 2 / AI) when moving upward */
            if ((g_vy < 0.0f) &&
                (g_by <= (float)(P2_Y + PADDLE_H)) &&
                ((g_by + (float)BALL_SIZE) >= (float)P2_Y) &&
                ((g_bx + (float)BALL_SIZE) >= g_p2x) &&
                (g_bx <= (g_p2x + (float)PADDLE_W))) {

                float hit = ((g_bx + ((float)BALL_SIZE / 2.0f)) - (g_p2x + ((float)PADDLE_W / 2.0f)))
                          / ((float)PADDLE_W / 2.0f);
                if (hit > 1.0f)  { hit = 1.0f; }
                if (hit < -1.0f) { hit = -1.0f; }

                g_vy = -g_vy * BALL_SPEEDUP;
                if (g_vy > BALL_MAX_VY) {
                    g_vy = BALL_MAX_VY;
                }
                g_vx = hit * BALL_MAX_VX;
                g_by = (float)(P2_Y + PADDLE_H);
                Motor_Buzz(1, 80U);
            }

            /* Check scoring (ball passed top or bottom edge) */
            if ((g_by + (float)BALL_SIZE) < 0.0f) {
                /* Ball exited top -> Player 1 scores */
                g_score_p1++;
                g_last_scorer = 1U;
                g_state_ts    = HAL_GetTick();
                g_state       = STATE_SCORED;
                Motor_Buzz(0, 300U);
                Motor_Buzz(1, 300U);
                reset_ball(0);
            } else if (g_by > (float)SCREEN_H) {
                /* Ball exited bottom -> Player 2 / AI scores */
                g_score_p2++;
                g_last_scorer = 2U;
                g_state_ts    = HAL_GetTick();
                g_state       = STATE_SCORED;
                Motor_Buzz(0, 300U);
                Motor_Buzz(1, 300U);
                reset_ball(1);
            }
            break;
        }

        case STATE_SCORED:
            update_paddles();
            if ((HAL_GetTick() - g_state_ts) >= SCORED_WAIT_MS) {
                if ((g_score_p1 >= WIN_SCORE) || (g_score_p2 >= WIN_SCORE)) {
                    g_state = STATE_GAME_OVER;
                } else {
                    g_state = STATE_PLAYING;
                }
            }
            break;

        case STATE_GAME_OVER:
            if (touch.just_pressed) {
                g_state = STATE_MENU;
            }
            break;
    }
}

static void draw_menu(void) {
    BSP_LCD_Clear(LCD_COLOR_BLACK);

    /* Title */
    BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
    BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
    BSP_LCD_SetFont(&Font24);
    BSP_LCD_DisplayStringAt(0U, 34U, (uint8_t *)"PONG", CENTER_MODE);

    BSP_LCD_SetTextColor(LCD_COLOR_LIGHTGRAY);
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_DisplayStringAt(0U, 72U, (uint8_t *)"CHON CHE DO CHOI", CENTER_MODE);

    /* Button 1: 2 NGUOI */
    BSP_LCD_SetTextColor(LCD_COLOR_DARKBLUE);
    BSP_LCD_FillRect(BTN_X, BTN_2P_Y, BTN_W, BTN_H);
    BSP_LCD_SetTextColor(LCD_COLOR_CYAN);
    BSP_LCD_DrawRect(BTN_X, BTN_2P_Y, BTN_W, BTN_H);
    BSP_LCD_SetBackColor(LCD_COLOR_DARKBLUE);
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_SetFont(&Font20);
    BSP_LCD_DisplayStringAt(0U, BTN_2P_Y + 19U, (uint8_t *)"2 NGUOI", CENTER_MODE);

    /* Button 2: DAU MAY */
    BSP_LCD_SetTextColor(LCD_COLOR_DARKGREEN);
    BSP_LCD_FillRect(BTN_X, BTN_AI_Y, BTN_W, BTN_H);
    BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
    BSP_LCD_DrawRect(BTN_X, BTN_AI_Y, BTN_W, BTN_H);
    BSP_LCD_SetBackColor(LCD_COLOR_DARKGREEN);
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_SetFont(&Font20);
    BSP_LCD_DisplayStringAt(0U, BTN_AI_Y + 19U, (uint8_t *)"DAU MAY", CENTER_MODE);

    /* Footer hint */
    BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
    BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_DisplayStringAt(0U, 290U, (uint8_t *)"DU 5 DIEM LA THANG", CENTER_MODE);
}

static void draw_arena(void) {
    char buf[16];

    BSP_LCD_Clear(LCD_COLOR_BLACK);

    /* Center dashed horizontal line (Y = 160) */
    BSP_LCD_SetTextColor(LCD_COLOR_DARKGRAY);
    for (uint16_t x = 4U; x < SCREEN_W; x += 16U) {
        uint16_t seg_w = ((x + 8U) <= SCREEN_W) ? 8U : (uint16_t)(SCREEN_W - x);
        BSP_LCD_FillRect(x, (SCREEN_H / 2U) - 1U, seg_w, 2U);
    }

    /* Scores near center line */
    BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
    BSP_LCD_SetFont(&Font20);

    /* Top player (P2 / MAY) score above center line */
    BSP_LCD_SetTextColor(LCD_COLOR_ORANGE);
    snprintf(buf, sizeof(buf), "%u", (unsigned int)g_score_p2);
    BSP_LCD_DisplayStringAt(10U, 132U, (uint8_t *)buf, LEFT_MODE);

    /* Bottom player (P1) score below center line */
    BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
    snprintf(buf, sizeof(buf), "%u", (unsigned int)g_score_p1);
    BSP_LCD_DisplayStringAt(10U, 168U, (uint8_t *)buf, LEFT_MODE);

    /* Small side tags on the right near center line */
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
    BSP_LCD_DisplayStringAt(10U, 138U,
                            (uint8_t *)((g_mode == MODE_VS_AI) ? "MAY" : "P2"),
                            RIGHT_MODE);
    BSP_LCD_DisplayStringAt(10U, 172U, (uint8_t *)"P1", RIGHT_MODE);

    /* Top paddle (Player 2 / AI) */
    int p2_ix = clamp_int((int)g_p2x, 0, SCREEN_W - PADDLE_W);
    BSP_LCD_SetTextColor(LCD_COLOR_ORANGE);
    BSP_LCD_FillRect((uint16_t)p2_ix, P2_Y, PADDLE_W, PADDLE_H);

    /* Bottom paddle (Player 1) */
    int p1_ix = clamp_int((int)g_p1x, 0, SCREEN_W - PADDLE_W);
    BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
    BSP_LCD_FillRect((uint16_t)p1_ix, P1_Y, PADDLE_W, PADDLE_H);

    /* Ball (or score notification during 1 s pause) */
    if (g_state == STATE_PLAYING) {
        int b_ix = clamp_int((int)g_bx, 0, SCREEN_W - BALL_SIZE);
        int b_iy = clamp_int((int)g_by, 0, SCREEN_H - BALL_SIZE);
        BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        BSP_LCD_FillRect((uint16_t)b_ix, (uint16_t)b_iy, BALL_SIZE, BALL_SIZE);
    } else if (g_state == STATE_SCORED) {
        const char *msg = (g_last_scorer == 1U)
                        ? "+1 P1"
                        : ((g_mode == MODE_VS_AI) ? "+1 MAY" : "+1 P2");
        BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
        BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
        BSP_LCD_SetFont(&Font20);
        BSP_LCD_DisplayStringAt(0U, 150U, (uint8_t *)msg, CENTER_MODE);
    }
}

static void draw_game_over(void) {
    char score_str[24];
    const char *winner = (g_score_p1 >= WIN_SCORE)
                       ? "P1 THANG!"
                       : ((g_mode == MODE_VS_AI) ? "MAY THANG!" : "P2 THANG!");

    BSP_LCD_Clear(LCD_COLOR_BLACK);

    BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
    BSP_LCD_SetTextColor(LCD_COLOR_RED);
    BSP_LCD_SetFont(&Font24);
    BSP_LCD_DisplayStringAt(0U, 60U, (uint8_t *)"KET THUC", CENTER_MODE);

    BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
    BSP_LCD_SetFont(&Font24);
    BSP_LCD_DisplayStringAt(0U, 120U, (uint8_t *)winner, CENTER_MODE);

    snprintf(score_str, sizeof(score_str), "P1 %u - %u %s",
             (unsigned int)g_score_p1,
             (unsigned int)g_score_p2,
             (g_mode == MODE_VS_AI) ? "MAY" : "P2");
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_SetFont(&Font16);
    BSP_LCD_DisplayStringAt(0U, 175U, (uint8_t *)score_str, CENTER_MODE);

    BSP_LCD_SetTextColor(LCD_COLOR_CYAN);
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_DisplayStringAt(0U, 245U, (uint8_t *)"CHAM MAN HINH DE VE MENU", CENTER_MODE);
}

void Game_Draw(void) {
    uint32_t back_layer = 1U - g_front_layer;
    BSP_LCD_SelectLayer(back_layer);

    switch (g_state) {
        case STATE_MENU:
            draw_menu();
            break;
        case STATE_PLAYING:
        case STATE_SCORED:
            draw_arena();
            break;
        case STATE_GAME_OVER:
            draw_game_over();
            break;
    }

    /* Atomic layer swap on Vertical Blanking to prevent screen tearing/flicker */
    BSP_LCD_SetLayerVisible_NoReload(back_layer, ENABLE);
    BSP_LCD_SetLayerVisible_NoReload(g_front_layer, DISABLE);
    BSP_LCD_Relaod(LCD_RELOAD_VERTICAL_BLANKING);

    uint32_t wait_start = HAL_GetTick();
    while ((LTDC->SRCR & LTDC_SRCR_VBR) != 0U) {
        Motor_Update();
        if ((HAL_GetTick() - wait_start) > 50U) {
            break;
        }
    }

    g_front_layer = back_layer;
}
