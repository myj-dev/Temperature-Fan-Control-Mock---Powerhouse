/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    control.c
  * @brief   Control logic placeholder for interview starter project.
  ******************************************************************************
  */
/* USER CODE END Header */

#include "control.h"
#include "stdbool.h"

static bool g_control_auto_mode = true;

void Control_SetAutoMode(bool autoMode)
{
	g_control_auto_mode = autoMode;
}

bool Control_GetAutoMode(void)
{
	return g_control_auto_mode;
}

uint8_t Control_ComputeAutoDuty(const ControlInputs *inputs)
{
  const float TEMP_SETPOINT = 28.0f;
  const float Kp = 10.0f;  /* 10% duty per degree above setpoint */

  if (!inputs || !inputs->sensor_valid) {
    return 100U;  /* Fail-safe: full speed on invalid input */
  }

  /* Temperature P-controller: duty = Kp * (temp - setpoint) */
  float temp_duty = Kp * (inputs->temperature_c - TEMP_SETPOINT);

  /* Clamp temperature duty to [0, 100] */
  if (temp_duty < 0.0f) {
    temp_duty = 0.0f;
  } else if (temp_duty > 100.0f) {
    temp_duty = 100.0f;
  }

  /* AQI minimum duty requirements */
  uint8_t aqi_min_duty = 0U;
  if (inputs->air_quality_index > 220) {
    aqi_min_duty = 100U;
  } else if (inputs->air_quality_index > 150) {
    aqi_min_duty = 60U;
  }

  /* Final duty is the larger of temperature duty and AQI minimum */
  uint8_t final_duty = (uint8_t)temp_duty;
  if (aqi_min_duty > final_duty) {
    final_duty = aqi_min_duty;
  }

  return final_duty;
}

