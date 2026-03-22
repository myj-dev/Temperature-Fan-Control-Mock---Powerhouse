/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    led.h
  * @brief   LED control module with blinking support
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef LED_H
#define LED_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize LED module
 */
void LED_Init(void);

/**
 * @brief Turn LED on
 */
void hw_led_on(void);

/**
 * @brief Turn LED off
 */
void hw_led_off(void);

/**
 * @brief Start LED blinking with specified period
 * @param period_ms Blink period in milliseconds (on and off each take half period)
 */
void led_start_blink(uint32_t period_ms);

/**
 * @brief Stop LED blinking and turn LED off
 */
void led_stop_blink(void);

/**
 * @brief Check if LED is currently blinking
 * @return true if blinking, false otherwise
 */
bool led_is_blinking(void);

#endif /* LED_H */
