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
  (void)inputs;
  /* TODO(candidates): implement P controller + AQI override + fail-safe behavior. */
  return 0U;
}

