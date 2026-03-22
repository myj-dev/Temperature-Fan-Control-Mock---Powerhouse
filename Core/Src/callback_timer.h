/**
 * @file timer.h
 * @brief 回調定時器模組標頭檔
 * @version 1.0.0
 *
 * 特性：
 * - 靜態記憶體分配，無動態記憶體
 * - 支援單次觸發和週期性定時器
 * - 可在回調中重新設定定時器
 * - ISR安全的操作（需配合中斷控制）
 * - 支援停止、重啟、查詢剩餘時間
 */

#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 配置：最大定時器數量 */
#ifndef TIMER_MAX_INSTANCES
#define TIMER_MAX_INSTANCES 16
#endif

/* 定時器ID類型 */
typedef int8_t timer_id_t;
#define TIMER_INVALID_ID    (-1)

/* 定時器模式 */
typedef enum {
    TIMER_MODE_ONE_SHOT = 0,    /* 單次觸發，超時後自動停止 */
    TIMER_MODE_PERIODIC         /* 週期性，超時後自動重載 */
} timer_mode_t;

/* 回調函數類型 */
typedef void (*timer_callback_t)(timer_id_t id, void *user_data);

/* 定時器狀態 */
typedef enum {
    TIMER_STATE_IDLE = 0,       /* 未使用 */
    TIMER_STATE_RUNNING,        /* 運行中 */
    TIMER_STATE_PAUSED          /* 暫停 */
} timer_state_t;

/* 定時器結構（內部使用，外部不直接訪問） */
typedef struct {
    uint32_t timeout;           /* 設定的超時時間（ticks） */
    uint32_t remaining;         /* 剩餘時間（ticks） */
    timer_callback_t callback;  /* 回調函數 */
    void *user_data;            /* 用戶數據 */
    timer_mode_t mode;          /* 定時器模式 */
    timer_state_t state;        /* 當前狀態 */
} timer_instance_t;

/* 模組初始化 */
void timer_init(void);

/* 創建並啟動定時器 */
timer_id_t timer_start(uint32_t timeout_ms, timer_mode_t mode,
                       timer_callback_t callback, void *user_data);

/* 停止指定定時器 */
bool timer_stop(timer_id_t id);

/* 暫停/恢復定時器 */
bool timer_pause(timer_id_t id);
bool timer_resume(timer_id_t id);

/* 重新設定超時時間（會重置剩餘時間） */
bool timer_restart(timer_id_t id, uint32_t new_timeout_ms);

/* 查詢狀態 */
timer_state_t timer_get_state(timer_id_t id);
uint32_t timer_get_remaining(timer_id_t id);
bool timer_is_running(timer_id_t id);

/* 核心函數：在系統tick中調用（通常每1ms調用一次） */
void timer_tick_handler(void);

/* 獲取當前系統tick計數（可選） */
uint32_t timer_get_system_tick(void);

#ifdef __cplusplus
}
#endif

#endif /* TIMER_H */
