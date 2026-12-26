#include "input.h"
#include "main.h"
#include "pong.h"

volatile uint16_t adc_buf[2] = { 2048U, 2048U }; /* [0] = PC3 (IN13), [1] = PA5 (IN5) */

static float        pot_f[2]         = { 2048.0f, 2048.0f };
static int          paddle_x[2]      = { (SCREEN_W - PADDLE_W) / 2, (SCREEN_W - PADDLE_W) / 2 };
static bool         prev_touched     = false;
static uint32_t     last_touch_ms    = 0U;
static TouchEvent_t current_touch    = { false, false, 0U, 0U };

static float read_raw_pot(int i) {
    uint16_t raw = adc_buf[i];
    if (raw > 4095U) {
        raw = 4095U;
    }
#if POT1_INVERT
    if (i == 0) {
        raw = (uint16_t)(4095U - raw);
    }
#endif
#if POT2_INVERT
    if (i == 1) {
        raw = (uint16_t)(4095U - raw);
    }
#endif
    return (float)raw;
}

void Input_Init(void) {
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buf, 2U) != HAL_OK) {
        Error_Handler();
    }

    /* Allow first DMA scan to populate adc_buf, then seed exponential filter */
    HAL_Delay(5U);
    pot_f[0] = read_raw_pot(0);
    pot_f[1] = read_raw_pot(1);
    prev_touched  = false;
    last_touch_ms = 0U;
}

int Paddle_ReadX(int i) {
    if (i < 0 || i > 1) {
        return 0;
    }
    return paddle_x[i];
}

void Input_Update(void) {
    /* 1. Filter both potentiometers (alpha = 0.25 per RULES.md) */
    for (int i = 0; i < 2; i++) {
        float raw = read_raw_pot(i);
        pot_f[i] += 0.25f * (raw - pot_f[i]);
        int x = (int)((pot_f[i] * (float)(SCREEN_W - PADDLE_W)) / 4095.0f);
        if (x < 0) {
            x = 0;
        } else if (x > (SCREEN_W - PADDLE_W)) {
            x = SCREEN_W - PADDLE_W;
        }
        paddle_x[i] = x;
    }

    /* 2. Poll STMPE811 touchscreen with rising-edge detection & 150 ms debounce */
    TS_StateTypeDef ts = {0};
    BSP_TS_GetState(&ts);

    bool now_touched = (ts.TouchDetected != 0U);
    current_touch.is_pressed   = now_touched;
    current_touch.just_pressed = false;

    if (now_touched) {
        uint16_t tx = ts.X;
        uint16_t ty = ts.Y;
        if (tx >= SCREEN_W) {
            tx = SCREEN_W - 1U;
        }
        if (ty >= SCREEN_H) {
            ty = SCREEN_H - 1U;
        }
#if TS_INVERT_Y
        ty = (uint16_t)((SCREEN_H - 1U) - ty);
#endif
        current_touch.x = tx;
        current_touch.y = ty;

        uint32_t now = HAL_GetTick();
        if (!prev_touched && ((now - last_touch_ms) >= 150U)) {
            current_touch.just_pressed = true;
            last_touch_ms = now;
        }
    }

    prev_touched = now_touched;
}

TouchEvent_t Input_GetTouch(void) {
    return current_touch;
}
