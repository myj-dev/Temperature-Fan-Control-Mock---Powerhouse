/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    buttons.c
  * @brief   Button event handling placeholder for interview starter project.
  ******************************************************************************
  */
/* USER CODE END Header */

#include "buttons.h"
#include "ring_buffer.h"
#include "callback_timer.h"
#include "main.h"

#define DEBOUNCE_MS 20

typedef enum
{
    BTN_PENDING_NONE = 0,
    BTN_PENDING_MODE,
    BTN_PENDING_DUTY
} btn_pending_t;

static ring_buffer_t button_queue;
static uint8_t button_q_mem[16];
static timer_id_t debounce_timer_id = TIMER_INVALID_ID;
static volatile btn_pending_t pending_button = BTN_PENDING_NONE;

static void debounce_callback(timer_id_t id, void *user_data)
{
    (void)id;
    (void)user_data;

    uint8_t btn_value = 0;

    if (pending_button == BTN_PENDING_MODE)
    {
        if (HAL_GPIO_ReadPin(BTN_MODE_GPIO_Port, BTN_MODE_Pin) == GPIO_PIN_RESET)
        {
            btn_value = BTN_MODE;
        }
    }
    else if (pending_button == BTN_PENDING_DUTY)
    {
        if (HAL_GPIO_ReadPin(BTN_DUTY_GPIO_Port, BTN_DUTY_Pin) == GPIO_PIN_RESET)
        {
            btn_value = BTN_DUTY;
        }
    }

    if (btn_value != 0)
    {
        rb_put(&button_queue, &btn_value);
    }

    pending_button = BTN_PENDING_NONE;
    debounce_timer_id = TIMER_INVALID_ID;
}

void Buttons_Init(void)
{
    rb_init(&button_queue, button_q_mem, 1, 16);
    pending_button = BTN_PENDING_NONE;
    debounce_timer_id = TIMER_INVALID_ID;
}

void Buttons_OnModeButtonPressed(void)
{
    if (pending_button == BTN_PENDING_NONE)
    {
        pending_button = BTN_PENDING_MODE;
        debounce_timer_id = timer_start(DEBOUNCE_MS, TIMER_MODE_ONE_SHOT,
                                        debounce_callback, NULL);
    }
}

void Buttons_OnDutyButtonPressed(void)
{
    if (pending_button == BTN_PENDING_NONE)
    {
        pending_button = BTN_PENDING_DUTY;
        debounce_timer_id = timer_start(DEBOUNCE_MS, TIMER_MODE_ONE_SHOT,
                                        debounce_callback, NULL);
    }
}

/* Yijun: read one btn value from queue. return 0 if no element in the btn queue */
uint8_t Buttons_GetPressedBtn(void)
{
	uint8_t btnValue = 0;
	if (RB_OK == rb_get(&button_queue, &btnValue))
	{
		return btnValue;
	}

	return 0;
}

