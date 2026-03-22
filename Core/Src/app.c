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
#include "led.h"
#include "mock_sensors.h"
#include "tim.h"
#include "uart_log.h"
#include <stdbool.h>
#include <stdio.h>

timer_id_t App_StatusPrintTaskTimerId;
timer_id_t App_ButtonHandleTaskTimerId;

static bool g_SensorErrorFlag = false;

void App_StatusPrintTask(timer_id_t id, void *user_data) {
  (void)id;
  (void)user_data;

  /* Collect status information from modules */
  UartLogStatus status;
  FilteredSensorData sensor = MockSensors_GetFilteredData();

  status.mode_auto = Control_GetAutoMode();
  status.temperature_c = sensor.temperature_c;
  status.air_quality_index = sensor.air_quality_index;
  status.fan_duty_percent = (uint8_t)(HAL_TIM_GetPWMDuty(0) + 0.5f);
  status.sensor_valid = sensor.valid;

  UartLog_PrintStatus(&status);
}

void App_ButtonHandleTask(timer_id_t id, void *user_data) {
  (void)id;
  (void)user_data;
  uint8_t btnValue = 0;

  btnValue = Buttons_GetPressedBtn();
  if (btnValue) {
    printf("Pressed button: %d\n", btnValue);
    if (btnValue == BTN_MODE) {
      /* Toggle current auto/manual mode */
      Control_SetAutoMode(!Control_GetAutoMode());

      /* don't override led behavior if sensor error */
      if (!g_SensorErrorFlag) {
        if (!Control_GetAutoMode()) {
          /* LED on for manual mode */
          hw_led_on();
        } else {
          /* led blink slowly for auto mode */
          led_start_blink(1000);
        }
      }
    } else if (btnValue == BTN_DUTY) {
      if (Control_GetAutoMode()) {
        /* not manual mode */
        return;
      }
      float currentDuty = HAL_TIM_GetPWMDuty(0);
      /* to simplify the float value comparation */
      int32_t intDuty = (int32_t)(currentDuty * 1000 + 0.5);
      if (intDuty == 0) {
        HAL_TIM_PWM_DutyChange(50);
      } else if (intDuty == 50000) {
        HAL_TIM_PWM_DutyChange(100);
      } else if (intDuty == 100000) {
        HAL_TIM_PWM_DutyChange(0);
      } else {
        HAL_TIM_PWM_DutyChange(50);
      }
    }
  }
}

void App_SensorUpdateTask(timer_id_t id, void *user_data) {
  (void)id;
  (void)user_data;

  /* update sensors data in 500 ms interval */
  MockSensors_Step500ms();

  /* Check for sensor errors */
  FilteredSensorData filtered_data = MockSensors_GetFilteredData();

  if (!filtered_data.valid) {
    /* Sensor error detected */
    if (!g_SensorErrorFlag) {
      /* First time detecting error - set up error state */
      g_SensorErrorFlag = true;
      UartLog_PrintError("SENSOR ERROR: Invalid or missing sensor data");
    }
    /* LED fast blink for sensor error */
    led_start_blink(200);
    /* Fail-safe fan duty */
    HAL_TIM_PWM_DutyChange(35);
  } else {
    /* Sensor data is valid */
    if (g_SensorErrorFlag) {
      /* Recovering from error */
      g_SensorErrorFlag = false;
      UartLog_PrintError("SENSOR OK: Data recovered");
      /* Restore LED based on current mode */
      if (!Control_GetAutoMode()) {
        hw_led_on();
      } else {
        led_start_blink(1000);
      }
    }
  }
}

void App_AutoControlTask(void) {
  if (!Control_GetAutoMode()) {
    /* not auto mode */
    return;
  }

  /* Get filtered sensor data */
  FilteredSensorData filtered_data = MockSensors_GetFilteredData();

  /* Prepare control inputs */
  ControlInputs inputs;
  inputs.temperature_c = filtered_data.temperature_c;
  inputs.air_quality_index = filtered_data.air_quality_index;
  inputs.sensor_valid = filtered_data.valid;
  inputs.setpoint_c = 25.0f; /* Target temperature: 25°C */
  inputs.kp = 5.0f;          /* Proportional gain */

  /* Compute duty via P-controller and apply */
  uint8_t duty = Control_ComputeAutoDuty(&inputs);
  HAL_TIM_PWM_DutyChange(duty);
}

void App_Init(void) {
  LED_Init();
  Buttons_Init();
  MockSensors_Init();
  UartLog_Init();
  App_StatusPrintTaskTimerId =
      timer_start(1000, TIMER_MODE_PERIODIC, App_StatusPrintTask, 0);
  App_ButtonHandleTaskTimerId =
      timer_start(5, TIMER_MODE_PERIODIC, App_ButtonHandleTask, 0);
  timer_start(500, TIMER_MODE_PERIODIC, App_SensorUpdateTask, 0);
}

void App_Process(void) {
  /* TODO(candidates): implement periodic sensor update, control loop, and UART
   * status logic. */
  timer_tick_handler();
  App_AutoControlTask();
}

void App_OnButtonModePressed(void) { Buttons_OnModeButtonPressed(); }

void App_OnButtonDutyPressed(void) { Buttons_OnDutyButtonPressed(); }
