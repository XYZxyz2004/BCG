#ifndef HRBR_PIPE_H
#define HRBR_PIPE_H

#include <stdint.h>
#include <stdbool.h>

/* 可调参数（也可在 .c 里改默认值）
 * - fs_hz: 采样率 (例如 200/500)
 * - 捕获缓冲：环形队列仅缓存“最近一小段原始点”，而不是整10秒
 */

typedef struct {
    uint16_t heart_rate_bpm;
    uint16_t breath_rate_bpm;
    bool     hr_valid;
    bool     br_valid;
} hrbr_pipe_result_t;

/* 初始化：在系统启动时调用一次（hrbr.c 也要在工程里） */
void hrbr_pipe_init(uint32_t fs_hz);

/* ISR里调用：只“写入一个原始ADC样本”到环形缓冲，绝不做计算 */
void hrbr_pipe_push_sample_isr(uint16_t adc_raw);

/* 主循环里反复调用：把缓冲里的样本喂给算法；到窗口会生成一次结果 */
void hrbr_pipe_poll(void);

/* 取结果（一次性消费）：若有新结果则返回true，并清除就绪标志 */
bool hrbr_pipe_take_latest(hrbr_pipe_result_t *out);

/* 诊断信息（可选） */
uint32_t hrbr_pipe_rb_overflow(void);
uint16_t hrbr_pipe_rb_fill(void);

#endif /* HRBR_PIPE_H */
