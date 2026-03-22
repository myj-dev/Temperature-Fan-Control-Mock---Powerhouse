/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    led.c
  * @brief   LED control module with timer-based blinking
  ******************************************************************************
  */
/* USER CODE END Header */

#include "led.h"
#include "main.h"
#include "callback_timer.h"

static timer_id_t led_blink_timer_id = TIMER_INVALID_ID;
static volatile bool led_blink_state = false;
static uint32_t led_blink_half_period_ms = 250; /* Default 500ms period */

/**
 * @brief Timer callback for LED blinking
 */
static void led_blink_callback(timer_id_t id, void *user_data) {
    (void)id;
    (void)user_data;

    led_blink_state = !led_blink_state;
    if (led_blink_state) {
        hw_led_on();
    } else {
        hw_led_off();
    }
}

void LED_Init(void) {
    led_blink_timer_id = TIMER_INVALID_ID;
    led_blink_state = false;
    hw_led_off();
}

void hw_led_on(void) {
    HAL_GPIO_WritePin(LED_STATUS_GPIO_Port, LED_STATUS_Pin, GPIO_PIN_SET);
}

void hw_led_off(void) {
    HAL_GPIO_WritePin(LED_STATUS_GPIO_Port, LED_STATUS_Pin, GPIO_PIN_RESET);
}

void led_start_blink(uint32_t period_ms) {
    /* Stop any existing blink */
    led_stop_blink();

    /* Calculate half period for on/off timing */
    if (period_ms < 2) {
        period_ms = 2; /* Minimum 2ms period */
    }
    led_blink_half_period_ms = period_ms / 2;

    /* Start with LED on */
    led_blink_state = true;
    hw_led_on();

    /* Create periodic timer for blinking */
    led_blink_timer_id = timer_start(led_blink_half_period_ms,
                                      TIMER_MODE_PERIODIC,
                                      led_blink_callback,
                                      NULL);
}

void led_stop_blink(void) {
    if (led_blink_timer_id != TIMER_INVALID_ID) {
        timer_stop(led_blink_timer_id);
        led_blink_timer_id = TIMER_INVALID_ID;
    }
    led_blink_state = false;
    hw_led_off();
}

bool led_is_blinking(void) {
    return (led_blink_timer_id != TIMER_INVALID_ID);
}
