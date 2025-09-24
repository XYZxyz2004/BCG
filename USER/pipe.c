#include "pipe.h"
#include "hrbr.h"        // 你已有的算法头文件
#include <string.h>

/* ---------------- 配置区（按需调整） ---------------- */

/* 环形缓冲大小：2^N 个样本。默认 2048 点（约 4KB 原始存储）。
 * 500 Hz 下 ≈ 4.1 秒容量；主循环只要及时 poll，就不会溢出。 */
#ifndef HRBR_RB_ORDER
#define HRBR_RB_ORDER 11u
#endif
#define HRBR_RB_SIZE   (1u << HRBR_RB_ORDER)
#define HRBR_RB_MASK   (HRBR_RB_SIZE - 1u)

/* 将原始 ADC 正数“居中”为有符号（算法更稳）。
 * 12位右对齐常见 0..4095 → 建议 2048。
 * 若前端已交流耦合，改为 0。注意：不在ISR里做这个减法！ */
#ifndef HRBR_CENTER_OFFSET
#define HRBR_CENTER_OFFSET 2048u
#endif

/* ---------------- 私有状态 ---------------- */
static hrbr_t                s_alg;
static volatile uint16_t     s_rb[HRBR_RB_SIZE];  // 存 raw ADC（uint16）
static volatile uint32_t     s_head = 0, s_tail = 0;
static volatile uint32_t     s_overflow = 0;

static volatile uint8_t      s_ready = 0;
static hrbr_pipe_result_t    s_latest;

/* ---------------- 工具 ---------------- */
static inline uint16_t rb_count(void){
    return (uint16_t)((s_head - s_tail) & HRBR_RB_MASK);
}
static inline bool rb_empty(void){
    return (s_head == s_tail);
}
static inline void rb_push_isr(uint16_t v){
    uint32_t next = (s_head + 1u) & HRBR_RB_MASK;
    if (next == s_tail) { s_overflow++; return; } // 满：丢1点并计数
    s_rb[s_head] = v;
    s_head = next;
}
static inline bool rb_pop(uint16_t *out){
    if (rb_empty()) return false;
    *out  = s_rb[s_tail];
    s_tail = (s_tail + 1u) & HRBR_RB_MASK;
    return true;
}

/* ---------------- 对外接口实现 ---------------- */
void hrbr_pipe_init(uint32_t fs_hz)
{
    memset((void*)s_rb, 0, sizeof(s_rb));
    s_head = s_tail = 0; s_overflow = 0;
    s_ready = 0;
    s_latest.heart_rate_bpm = 0;
    s_latest.breath_rate_bpm = 0;
    s_latest.hr_valid = false;
    s_latest.br_valid = false;

    hrbr_init(&s_alg, fs_hz);  // 初始化你的算法（窗口==10s）
}

void hrbr_pipe_push_sample_isr(uint16_t adc_raw)
{
    /* 仅入队原始值；不做减法、不做滤波，保证ISR极短 */
    rb_push_isr(adc_raw);
}

void hrbr_pipe_poll(void)
{
    uint16_t raw;
    /* 把队列里的样本“吃掉”，送入算法。减中心在此做。 */
    while (rb_pop(&raw)) {
        int16_t x = (int16_t)((raw > HRBR_CENTER_OFFSET) ? (raw - HRBR_CENTER_OFFSET)
                                                         : (-(int32_t)(HRBR_CENTER_OFFSET - raw)));
        if (hrbr_process_sample(&s_alg, x)) {
            hrbr_result_t r = hrbr_get_latest(&s_alg);
            s_latest.heart_rate_bpm  = r.heart_rate_bpm;
            s_latest.breath_rate_bpm = r.breath_rate_bpm;
            s_latest.hr_valid = r.hr_valid;
            s_latest.br_valid = r.br_valid;
            s_ready = 1;   // 有新结果
            /* 不中断继续吃样本；让上层在合适时刻 take 走结果即可 */
        }
    }
}

bool hrbr_pipe_take_latest(hrbr_pipe_result_t *out)
{
    if (!s_ready) return false;
    if (out) *out = s_latest;
    s_ready = 0;
    return true;
}

uint32_t hrbr_pipe_rb_overflow(void){ return s_overflow; }
uint16_t hrbr_pipe_rb_fill(void)    { return rb_count(); }
