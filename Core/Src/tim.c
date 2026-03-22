/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    tim.c
 * @brief   This file provides code for the configuration
 *          of the TIM instances.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "tim.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

TIM_HandleTypeDef htim3;

/* TIM3 init function */
void MX_TIM3_Init(void) {

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 159;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 100;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK) {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK) {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);
}

void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *tim_pwmHandle) {

  if (tim_pwmHandle->Instance == TIM3) {
    /* USER CODE BEGIN TIM3_MspInit 0 */

    /* USER CODE END TIM3_MspInit 0 */
    /* TIM3 clock enable */
    __HAL_RCC_TIM3_CLK_ENABLE();
    /* USER CODE BEGIN TIM3_MspInit 1 */

    /* USER CODE END TIM3_MspInit 1 */
  }
}
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *timHandle) {

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if (timHandle->Instance == TIM3) {
    /* USER CODE BEGIN TIM3_MspPostInit 0 */

    /* USER CODE END TIM3_MspPostInit 0 */

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**TIM3 GPIO Configuration
    PA6     ------> TIM3_CH1
    */
    GPIO_InitStruct.Pin = GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF2_TIM3;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USER CODE BEGIN TIM3_MspPostInit 1 */

    /* USER CODE END TIM3_MspPostInit 1 */
  }
}

void HAL_TIM_PWM_MspDeInit(TIM_HandleTypeDef *tim_pwmHandle) {

  if (tim_pwmHandle->Instance == TIM3) {
    /* USER CODE BEGIN TIM3_MspDeInit 0 */

    /* USER CODE END TIM3_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_TIM3_CLK_DISABLE();
    /* USER CODE BEGIN TIM3_MspDeInit 1 */

    /* USER CODE END TIM3_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */
void HAL_TIM_PWM_DutyChange(uint8_t new_duty) {
  // 假設 htim1 是你的定時器句柄，TIM_CHANNEL_1 是通道
  uint32_t new_duty_percent = 75;        // 想要設置的佔空比 0-100
  uint32_t period = htim3.Instance->ARR; // 獲取當前週期值

  // 計算比較值 (防止除以零或溢出)
  uint32_t compare_value = (new_duty_percent * (period + 1)) / 100;

  if (new_duty == 0) {
    HAL_TIM_PWM_MspDeInit(&htim3);
  }

  // 限制範圍 (可選，確保不超過 ARR)
  if (compare_value > period)
    compare_value = period;

  // 動態修改
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, compare_value);
  HAL_TIM_PWM_MspInit(&htim3);
}

/**
 * @brief  获取TIM3通道1当前PWM占空比（百分比或原始值）
 * @param  return_raw: 0=返回百分比(0.0~100.0), 1=返回原始CCR值
 * @retval 占空比值（根据return_raw决定格式）
 *
 * @note   适用于TIM_OCMODE_PWM1/PWM2模式
 * @note   必须在PWM初始化完成后调用
 */
float HAL_TIM_GetPWMDuty(uint8_t return_raw) {
  uint32_t ccr1;
  uint32_t arr;
  float duty_percent;

  /* 1. 读取当前寄存器值 */
  ccr1 = TIM3->CCR1; // 捕获/比较寄存器1
  arr = TIM3->ARR;   // 自动重装载寄存器

  /* 2. 安全检查：防止除零 */
  if (arr == 0) {
    return (return_raw) ? 0.0f : 0.0f;
  }

  /* 3. 计算占空比 */
  // PWM1模式: 有效电平在CNT < CCR时
  // 占空比 = CCR / (ARR + 1) * 100%
  // 注意：ARR寄存器值是周期-1，实际周期是ARR+1
  duty_percent = ((float)(ccr1 + 1) * 100.0f) / ((float)(arr + 1));

  /* 4. 限幅保护（防止寄存器异常值） */
  if (duty_percent > 100.0f) {
    duty_percent = 100.0f;
  } else if (duty_percent < 0.0f) {
    duty_percent = 0.0f;
  }

  return (return_raw) ? (float)ccr1 : duty_percent;
}
/* USER CODE END 1 */
