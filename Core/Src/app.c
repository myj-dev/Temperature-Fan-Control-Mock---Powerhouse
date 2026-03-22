/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    app.c
 * @brief   Application orchestration module for interview starter project.
 ******************************************************************************
 */
/* USER CODE END Header */

#include "app.h"

#include "buttons.h"
#include "callback_timer.h"
#include "control.h"
#include "mock_sensors.h"
#include "uart_log.h"
#include <stdio.h>

timer_id_t App_StatusPrintTaskTimerId;
timer_id_t App_ButtonHandleTaskTimerId;

void App_StatusPrintTask(timer_id_t id, void *user_data) { printf("Temperature: "); }

void App_ButtonHandleTask(timer_id_t id, void *user_data)
{
	uint8_t btnValue = 0;

	btnValue = Buttons_GetPressedBtn();
	if (btnValue)
	{
		printf("Pressed button: %d\n", btnValue);
	}
}

void App_ControlTask(void)
{

}

void App_Init(void) {
  Buttons_Init();
  MockSensors_Init();
  UartLog_Init();
  App_StatusPrintTaskTimerId =
      timer_start(1000, TIMER_MODE_PERIODIC, App_StatusPrintTask, 0);
  App_ButtonHandleTaskTimerId = timer_start(5, TIMER_MODE_PERIODIC, App_ButtonHandleTask, 0);
}

void App_Process(void) {
  /* TODO(candidates): implement periodic sensor update, control loop, and UART
   * status logic. */
  timer_tick_handler();
}

void App_OnButtonModePressed(void) { Buttons_OnModeButtonPressed(); }

void App_OnButtonDutyPressed(void) { Buttons_OnDutyButtonPressed(); }
