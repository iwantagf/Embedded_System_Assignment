#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

/**
 * @brief Initialize PE2 (Motor 1) and PE3 (Motor 2) as push-pull outputs,
 *        immediately driven LOW (0) to prevent unintended vibration at boot.
 */
void Motor_Init(void);

/**
 * @brief Trigger non-blocking vibration on motor index (0 = PE2, 1 = PE3).
 * @param index 0 for Player 1 (PE2), 1 for Player 2 / AI (PE3).
 * @param ms    Duration in milliseconds (e.g. 80 ms hit, 300 ms score).
 */
void Motor_Buzz(int index, uint32_t ms);

/**
 * @brief Stop all motors immediately.
 */
void Motor_StopAll(void);

/**
 * @brief Non-blocking update; call continuously in the main loop.
 */
void Motor_Update(void);

#endif /* MOTOR_H */
