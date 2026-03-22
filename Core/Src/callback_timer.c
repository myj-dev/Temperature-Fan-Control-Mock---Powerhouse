/**
 * @file timer.c
 * @brief Timer module implementation
 */

#include "callback_timer.h"
#include "stm32f4xx_hal.h"

/* 靜態定時器池 */
static timer_instance_t s_timers[TIMER_MAX_INSTANCES];
static volatile bool s_in_callback = false;

/**
 * @brief Initialize timer module
 */
void timer_init(void) {
  for (int i = 0; i < TIMER_MAX_INSTANCES; i++) {
    s_timers[i].state = TIMER_STATE_IDLE;
    s_timers[i].callback = NULL;
  }
  s_in_callback = false;
}

/**
 * @brief 尋找空閒定時器槽位
 */
static timer_id_t find_free_slot(void) {
  for (int i = 0; i < TIMER_MAX_INSTANCES; i++) {
    if (s_timers[i].state == TIMER_STATE_IDLE) {
      return (timer_id_t)i;
    }
  }
  return TIMER_INVALID_ID;
}

/**
 * @brief 檢查定時器ID是否有效
 */
static bool is_valid_id(timer_id_t id) {
  return (id >= 0 && id < TIMER_MAX_INSTANCES);
}

/**
 * @brief 創建並啟動定時器
 *
 * @param timeout_ms  超時時間（毫秒）
 * @param mode        TIMER_MODE_ONE_SHOT 或 TIMER_MODE_PERIODIC
 * @param callback    超時回調函數（不能為NULL）
 * @param user_data   傳遞給回調的用戶數據（可為NULL）
 * @return 定時器ID，失敗返回 TIMER_INVALID_ID
 */
timer_id_t timer_start(uint32_t timeout_ms, timer_mode_t mode,
                       timer_callback_t callback, void *user_data) {
  if (callback == NULL || timeout_ms == 0) {
    return TIMER_INVALID_ID;
  }

  timer_id_t id = find_free_slot();
  if (id == TIMER_INVALID_ID) {
    return TIMER_INVALID_ID; /* 無可用槽位 */
  }

  timer_instance_t *timer = &s_timers[id];

  timer->timeout = timeout_ms;
  timer->remaining = timeout_ms;
  timer->callback = callback;
  timer->user_data = user_data;
  timer->mode = mode;
  timer->state = TIMER_STATE_RUNNING;

  return id;
}

/**
 * @brief 停止並釋放定時器
 */
bool timer_stop(timer_id_t id) {
  if (!is_valid_id(id)) {
    return false;
  }

  /* 如果在回調中，不能停止自己（避免問題） */
  if (s_in_callback && s_timers[id].state == TIMER_STATE_RUNNING) {
    /* 標記為停止，但不立即釋放，由 tick handler 清理 */
    s_timers[id].mode = TIMER_MODE_ONE_SHOT; /* 確保不會重啟 */
    s_timers[id].remaining = 0;              /* 立即超時但不執行回調 */
    return true;
  }

  s_timers[id].state = TIMER_STATE_IDLE;
  s_timers[id].callback = NULL;
  return true;
}

/**
 * @brief 暫停定時器（保留剩餘時間）
 */
bool timer_pause(timer_id_t id) {
  if (!is_valid_id(id) || s_timers[id].state != TIMER_STATE_RUNNING) {
    return false;
  }

  s_timers[id].state = TIMER_STATE_PAUSED;
  return true;
}

/**
 * @brief 恢復暫停的定時器
 */
bool timer_resume(timer_id_t id) {
  if (!is_valid_id(id) || s_timers[id].state != TIMER_STATE_PAUSED) {
    return false;
  }

  s_timers[id].state = TIMER_STATE_RUNNING;
  return true;
}

/**
 * @brief 重新啟動定時器（可選新超時時間）
 */
bool timer_restart(timer_id_t id, uint32_t new_timeout_ms) {
  if (!is_valid_id(id)) {
    return false;
  }

  timer_instance_t *timer = &s_timers[id];

  if (timer->state == TIMER_STATE_IDLE) {
    return false;
  }

  if (new_timeout_ms > 0) {
    timer->timeout = new_timeout_ms;
  }

  timer->remaining = timer->timeout;
  timer->state = TIMER_STATE_RUNNING;

  return true;
}

/**
 * @brief 獲取定時器狀態
 */
timer_state_t timer_get_state(timer_id_t id) {
  if (!is_valid_id(id)) {
    return TIMER_STATE_IDLE;
  }
  return s_timers[id].state;
}

/**
 * @brief 獲取剩餘時間（毫秒）
 */
uint32_t timer_get_remaining(timer_id_t id) {
  if (!is_valid_id(id)) {
    return 0;
  }

  timer_instance_t *timer = &s_timers[id];
  if (timer->state != TIMER_STATE_RUNNING) {
    return (timer->state == TIMER_STATE_PAUSED) ? timer->remaining : 0;
  }

  return timer->remaining;
}

/**
 * @brief 檢查定時器是否運行中
 */
bool timer_is_running(timer_id_t id) {
  return (is_valid_id(id) && s_timers[id].state == TIMER_STATE_RUNNING);
}

/**
 * @brief 核心函數：在系統tick中調用
 *
 * 調用頻率決定定時器精度。通常每1ms調用一次（1kHz tick）。
 * 必須在中斷上下文或主循環中定期調用。
 *
 * 執行時間：O(n)，n = TIMER_MAX_INSTANCES
 * 對於16個定時器，在48MHz ARM Cortex-M上約需 <10us
 */
void timer_tick_handler(void) {

  for (int i = 0; i < TIMER_MAX_INSTANCES; i++) {
    timer_instance_t *timer = &s_timers[i];

    if (timer->state != TIMER_STATE_RUNNING) {
      continue;
    }

    /* 遞減計時 */
    if (timer->remaining > 0) {
      timer->remaining--;
    }

    /* 檢查超時 */
    if (timer->remaining == 0) {
      timer_callback_t cb = timer->callback;
      void *data = timer->user_data;

      /* 週期性定時器重載 */
      if (timer->mode == TIMER_MODE_PERIODIC) {
        timer->remaining = timer->timeout;
      } else {
        /* 單次模式：先標記為IDLE，避免回調中重入問題 */
        timer->state = TIMER_STATE_IDLE;
        timer->callback = NULL;
      }

      /* 執行回調 */
      if (cb != NULL) {
        s_in_callback = true;
        cb((timer_id_t)i, data);
        s_in_callback = false;
      }

      /* 檢查單次模式是否已在回調中被停止 */
      if (timer->mode == TIMER_MODE_ONE_SHOT &&
          timer->state == TIMER_STATE_IDLE) {
        timer->callback = NULL; /* 確保清理 */
      }
    }
  }
}

/**
 * @brief 獲取系統運行tick數
 */
uint32_t timer_get_system_tick(void) { return uwTick; }
