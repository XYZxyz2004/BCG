#ifndef HRBR_H
#define HRBR_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t heart_rate_bpm;
    uint16_t breath_rate_bpm;
    bool     hr_valid;
    bool     br_valid;
} hrbr_result_t;

/* 算法状态（尽量简单） */
typedef struct {
    /* 基本配置 */
    uint32_t fs;                 // 采样率Hz
    uint32_t win_samples;        // 窗口样本数（默认=fs*10）

    /* 去直流与平滑（共用一份原始->去直流->两路平滑） */
    float dc;                    // DC跟踪（EMA）
    float smooth_hr;             // 心率支路平滑
    float smooth_br;             // 呼吸支路平滑
    float env_hr;                // 心率包络（EMA|x|）
    float env_br;                // 呼吸包络（EMA|x|）

    /* 峰检测与间期统计（简单阈值+不应期+均值间期） */
    uint32_t t;                  // 已处理样本数
    uint8_t  above_hr, above_br; // 是否在阈值之上（上升沿判定）
    uint32_t last_pk_hr, last_pk_br;
    uint32_t sum_rr_hr, sum_rr_br; // 间期求和
    uint16_t cnt_rr_hr, cnt_rr_br; // 间期计数
    uint32_t refr_hr, refr_br;   // 不应期样本数

    /* 窗口控制与输出 */
    uint32_t win_count;
    hrbr_result_t latest;
    uint8_t  ready;
} hrbr_t;

/* 初始化：告诉算法采样率（例如 200/500Hz） */
void hrbr_init(hrbr_t *s, uint32_t fs_hz);

/* 复位内部状态（不改配置） */
void hrbr_reset(hrbr_t *s);

/* 每来一个样本（int16，已居中或未居中都可）就喂一次。
   当累计到窗口（默认10s）会返回 true，结果可用 hrbr_get_latest() 取。 */
bool hrbr_process_sample(hrbr_t *s, int16_t sample);

/* 读取最近一次窗口结果（不清 ready） */
static inline hrbr_result_t hrbr_get_latest(const hrbr_t *s) { return s->latest; }

/* 读取并清除 ready（一次性消费） */
static inline bool hrbr_take_latest(hrbr_t *s, hrbr_result_t *out) {
    if (!s->ready) return false;
    if (out) *out = s->latest;
    s->ready = 0;
    return true;
}

#endif /* HRBR_H */
