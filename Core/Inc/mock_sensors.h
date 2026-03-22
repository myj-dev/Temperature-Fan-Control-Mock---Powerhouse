/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    mock_sensors.h
 * @brief   Mock sensor interface for interview starter project.
 ******************************************************************************
 */
/* USER CODE END Header */

#ifndef MOCK_SENSORS_H
#define MOCK_SENSORS_H

#include <stdint.h>

typedef struct {
  float temperature_c;
  uint16_t air_quality_index;
  uint8_t valid;
} MockSensorSample;

/* ============================================
   滤波后数据结构
   ============================================ */
typedef struct {
  float temperature_c;        // 滤波后温度
  uint16_t air_quality_index; // 滤波后AQI
  uint8_t valid;              // 最终有效性标志
  uint32_t sample_count;      // 有效采样计数
} FilteredSensorData;

void MockSensors_Init(void);
void MockSensors_Step500ms(void);
MockSensorSample MockSensors_GetLatest(void);
FilteredSensorData MockSensors_GetFilteredData(void);

#endif /* MOCK_SENSORS_H */
