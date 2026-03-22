/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    uart_log.c
  * @brief   UART logging implementation
  ******************************************************************************
  */
/* USER CODE END Header */

#include "uart_log.h"
#include "control.h"
#include "mock_sensors.h"
#include "tim.h"
#include <stdio.h>

void UartLog_Init(void)
{
  printf("\r\n=== Temperature Fan Control System ===\r\n");
  printf("Build: " __DATE__ " " __TIME__ "\r\n");
  printf("=====================================\r\n\r\n");
}

void UartLog_PrintStatus(const UartLogStatus *status)
{
  if (status) {
    /* Use provided status data */
    printf("[%s] Temp: %.1fC, AQI: %u, Duty: %u%% [%s]\r\n",
           status->mode_auto ? "AUTO" : "MANU",
           status->temperature_c,
           status->air_quality_index,
           status->fan_duty_percent,
           status->sensor_valid ? "OK" : "ERROR");
  } else {
    /* Gather data from modules directly */
    FilteredSensorData sensor = MockSensors_GetFilteredData();
    float duty = HAL_TIM_GetPWMDuty(0);
    uint8_t duty_percent = (uint8_t)(duty + 0.5f);

    printf("[%s] Temp: %.1fC, AQI: %u, Duty: %u%% [%s]\r\n",
           Control_GetAutoMode() ? "AUTO" : "MANU",
           sensor.temperature_c,
           sensor.air_quality_index,
           duty_percent,
           sensor.valid ? "OK" : "ERROR");
  }
}

void UartLog_PrintError(const char *message)
{
  if (message) {
    printf("[ERROR] %s\r\n", message);
  }
}

