#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stdint.h>

/* Set to 1 if a potentiometer moves the paddle in the opposite direction */
#define POT1_INVERT     0
#define POT2_INVERT     0

/* Set to 1 if touchscreen Y coordinate appears inverted on your board revision */
#define TS_INVERT_Y     0

typedef struct {
    bool     just_pressed; /* Rising-edge touch event (true for 1 game tick only) */
    bool     is_pressed;   /* Current raw touch state */
    uint16_t x;
    uint16_t y;
} TouchEvent_t;

extern volatile uint16_t adc_buf[2]; /* [0] = PC3 (IN13), [1] = PA5 (IN5) */

/**
 * @brief Initialize input filter state and start continuous ADC1 DMA transfer.
 */
void Input_Init(void);

/**
 * @brief Sample potentiometers and touchscreen (call once per 20 ms game tick).
 */
void Input_Update(void);

/**
 * @brief Read filtered left-edge X coordinate for paddle i (0 = P1, 1 = P2).
 */
int Paddle_ReadX(int i);

/**
 * @brief Return the latest touchscreen event (rising-edge filtered).
 */
TouchEvent_t Input_GetTouch(void);

#endif /* INPUT_H */
