/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    mock_sensors.c
 * @brief   Mock sensor implementation placeholder for interview starter
 *project.
 ******************************************************************************
 */
/* USER CODE END Header */

#include "mock_sensors.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* ============================================
    Filter Configuration Parameters
   ============================================ */

// First-order low-pass filter coefficient (α = 0.2, cutoff frequency approx 0.8Hz @ 2Hz sampling rate)
// Larger value yields faster response, stronger filtering
#define TEMP_ALPHA_NUMERATOR 1
#define TEMP_ALPHA_DENOMINATOR 5

// Air quality sliding window size (median filter + moving average)
#define AQI_WINDOW_SIZE 5
#define AQI_MEDIAN_IDX 2 // 中位数索引 (5个元素排序后的中间)

// 异常值检测阈值
#define TEMP_MAX_JUMP_C 5.0f // 单次最大跳变5度视为异常
#define AQI_MAX_JUMP 100     // AQI单次最大跳变100视为异常

// 无效数据保持策略：最多保持N次采样使用旧值
#define MAX_INVALID_HOLD_COUNT 3

/* ============================================
   内部状态 (静态变量，模块私有)
   ============================================ */
static struct {
  // 温度滤波状态
  float temp_filtered;   // 当前滤波值
  float temp_prev_raw;   // 上一次的原始值（用于异常检测）
  bool temp_initialized; // 是否已初始化

  // AQI滤波状态 (环形缓冲区)
  uint16_t aqi_window[AQI_WINDOW_SIZE];
  uint8_t aqi_window_index;
  bool aqi_window_full;

  // 有效性管理
  uint8_t consecutive_invalid;   // 连续无效计数
  FilteredSensorData last_valid; // 上一次有效数据

  // 统计信息
  uint32_t total_samples;
  uint32_t rejected_samples;
} g_filter_state;

/* ============================================
   辅助函数声明
   ============================================ */
static bool detect_anomaly_temperature(float raw, float prev);
static bool detect_anomaly_aqi(uint16_t raw, uint16_t prev);
static uint16_t median_filter_aqi(uint16_t new_sample);
static void bubble_sort_uint16(uint16_t *arr, uint8_t len);
static MockSensorSample g_sample = {25.0f, 40U, 1U};

void MockSensors_Init(void) {
  g_sample.temperature_c = 25.0f;
  g_sample.air_quality_index = 40U;
  g_sample.valid = 1U;
}

void MockSensors_Step500ms(void) {
  /* TODO(candidates): replace with deterministic mocked profile and
   * invalid-data cases. */

  // 1. 获取原始数据
  MockSensorSample raw = MockSensors_GetLatest();
  g_filter_state.total_samples++;

  // 2. 初始化检查（首次运行）
  if (!g_filter_state.temp_initialized) {
    if (raw.valid) {
      g_filter_state.temp_filtered = raw.temperature_c;
      g_filter_state.temp_prev_raw = raw.temperature_c;
      g_filter_state.temp_initialized = true;

      // 初始化AQI窗口
      for (int i = 0; i < AQI_WINDOW_SIZE; i++) {
        g_filter_state.aqi_window[i] = raw.air_quality_index;
      }
      g_filter_state.aqi_window_full = true;

      // 保存初始有效数据
      g_filter_state.last_valid.temperature_c = raw.temperature_c;
      g_filter_state.last_valid.air_quality_index = raw.air_quality_index;
      g_filter_state.last_valid.valid = 1;
      g_filter_state.last_valid.sample_count = 1;

      g_filter_state.consecutive_invalid = 0;
    }
    // 首次无有效数据，保持默认零值
    return;
  }

  // 3. 数据有效性综合判断
  bool raw_valid = (raw.valid != 0);
  bool temp_anomaly = detect_anomaly_temperature(raw.temperature_c,
                                                 g_filter_state.temp_prev_raw);
  bool aqi_anomaly = detect_anomaly_aqi(
      raw.air_quality_index, g_filter_state.last_valid.air_quality_index);

  bool use_raw_data = raw_valid && !temp_anomaly && !aqi_anomaly;

  // 4. 温度滤波处理
  float temp_out;
  if (use_raw_data) {
    // 一阶低通滤波: y[n] = α*x[n] + (1-α)*y[n-1]
    // 使用定点化友好的分数运算避免浮点除法
    temp_out = ((TEMP_ALPHA_NUMERATOR * raw.temperature_c) +
                ((TEMP_ALPHA_DENOMINATOR - TEMP_ALPHA_NUMERATOR) *
                 g_filter_state.temp_filtered)) /
               TEMP_ALPHA_DENOMINATOR;

    g_filter_state.temp_prev_raw = raw.temperature_c;
    g_filter_state.consecutive_invalid = 0;
  } else {
    // 使用预测/保持策略
    g_filter_state.rejected_samples++;
    g_filter_state.consecutive_invalid++;

    if (g_filter_state.consecutive_invalid <= MAX_INVALID_HOLD_COUNT) {
      // 保持上一次的滤波值（简单预测）
      temp_out = g_filter_state.temp_filtered;
    } else {
      // 长期无效，缓慢衰减向默认值或最后有效值
      // 这里选择保持最后值，实际系统可加入更复杂的预测
      temp_out = g_filter_state.last_valid.temperature_c;
    }
  }
  g_filter_state.temp_filtered = temp_out;

  // 5. AQI滤波处理 (中值滤波 + 滑动平均)
  uint16_t aqi_out;
  if (use_raw_data || (raw_valid && !aqi_anomaly)) {
    // 即使温度异常，AQI可能有效，单独处理
    aqi_out = median_filter_aqi(raw.air_quality_index);
  } else {
    // 无效数据：不更新窗口，使用窗口中位数作为输出
    uint16_t sorted_window[AQI_WINDOW_SIZE];
    memcpy(sorted_window, g_filter_state.aqi_window, sizeof(sorted_window));
    bubble_sort_uint16(sorted_window, AQI_WINDOW_SIZE);
    aqi_out = sorted_window[AQI_MEDIAN_IDX];
  }

  // 6. 更新全局状态
  g_filter_state.last_valid.temperature_c = temp_out;
  g_filter_state.last_valid.air_quality_index = aqi_out;
  g_filter_state.last_valid.valid =
      (g_filter_state.consecutive_invalid == 0) ? 1 : 0;
  g_filter_state.last_valid.sample_count++;
}

MockSensorSample MockSensors_GetLatest(void) { return g_sample; }

/* ============================================
   数据访问接口
   ============================================ */
FilteredSensorData MockSensors_GetFilteredData(void) {
  return g_filter_state.last_valid;
}

void MockSensors_GetFilterStats(uint32_t *total, uint32_t *rejected) {
  if (total)
    *total = g_filter_state.total_samples;
  if (rejected)
    *rejected = g_filter_state.rejected_samples;
}

void MockSensors_FilterReset(void) {
  memset(&g_filter_state, 0, sizeof(g_filter_state));
}

/* ============================================
   内部函数实现
   ============================================ */

/**
 * @brief 温度异常检测 - 检测物理上不可能的跳变
 */
static bool detect_anomaly_temperature(float raw, float prev) {
  float diff = raw - prev;
  if (diff < 0)
    diff = -diff;

  // 首次采样或明显异常
  if (diff > TEMP_MAX_JUMP_C) {
    return true; // 异常
  }

  // 范围检查（根据实际传感器调整）
  if (raw < -40.0f || raw > 125.0f) {
    return true;
  }

  return false;
}

/**
 * @brief AQI异常检测
 */
static bool detect_anomaly_aqi(uint16_t raw, uint16_t prev) {
  int diff = (int)raw - (int)prev;
  if (diff < 0)
    diff = -diff;

  if (diff > AQI_MAX_JUMP) {
    return true;
  }

  // AQI有效范围 0-500
  if (raw > 500) {
    return true;
  }

  return false;
}

/**
 * @brief 中值滤波器实现 - 有效去除脉冲噪声
 */
static uint16_t median_filter_aqi(uint16_t new_sample) {
  // 更新环形缓冲区
  g_filter_state.aqi_window[g_filter_state.aqi_window_index] = new_sample;
  g_filter_state.aqi_window_index =
      (g_filter_state.aqi_window_index + 1) % AQI_WINDOW_SIZE;

  if (!g_filter_state.aqi_window_full && g_filter_state.aqi_window_index == 0) {
    g_filter_state.aqi_window_full = true;
  }

  // 复制并排序（小数组，冒泡排序足够高效）
  uint16_t sorted[AQI_WINDOW_SIZE];
  memcpy(sorted, g_filter_state.aqi_window, sizeof(sorted));
  bubble_sort_uint16(sorted, AQI_WINDOW_SIZE);

  // 返回中位数
  return sorted[AQI_MEDIAN_IDX];
}

/**
 * @brief 冒泡排序（针对小数组优化）
 */
static void bubble_sort_uint16(uint16_t *arr, uint8_t len) {
  for (uint8_t i = 0; i < len - 1; i++) {
    for (uint8_t j = 0; j < len - 1 - i; j++) {
      if (arr[j] > arr[j + 1]) {
        uint16_t temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
      }
    }
  }
}
