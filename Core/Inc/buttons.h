/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    buttons.h
 * @brief   Button event handling interface for interview starter project.
 ******************************************************************************
 */
/* USER CODE END Header */

#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>

typedef enum btn_value {
  BTN_MODE,
  BTN_DUTY,
} Button_Value_t;

void Buttons_Init(void);
void Buttons_OnModeButtonPressed(void);
void Buttons_OnDutyButtonPressed(void);
uint8_t Buttons_GetPressedBtn(void);

#endif /* BUTTONS_H */
