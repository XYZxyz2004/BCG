#include "hrbr.h"

/* ---------------- 可调参数（先这样跑，稳定后再微调） ---------------- */
#define HRBR_WINDOW_SEC        10u     /* 窗口：10秒出一次 */
#define HR_MIN_BPM             40u
#define HR_MAX_BPM             180u
#define BR_MIN_BPM             6u
#define BR_MAX_BPM             40u

/* 去直流与平滑的 EMA 系数（0~1，越大越快） */
#define ALPHA_DC               0.001f  /* DC 跟踪很慢，稳定 */
#define ALPHA_SMOOTH_HR        0.10f   /* 心率支路平滑较快 */
#define ALPHA_SMOOTH_BR        0.02f   /* 呼吸支路平滑更慢 */
#define BETA_ENV_HR            0.02f   /* 包络EMA */
#define BETA_ENV_BR            0.01f

/* 峰检测阈值系数与迟滞（简单有效） */
#define THR_K_HR               0.6f
#define THR_K_BR               0.5f
#define HYST_RATIO             0.6f    /* 低于阈值×此系数才认为离开 */

static inline uint32_t clampu32(uint32_t v, uint32_t lo, uint32_t hi){
    if (v < lo) return lo; if (v > hi) return hi; return v;
}

/* 合法间期判定：按BPM上下界换算为样本数 */
static inline bool interval_ok(uint32_t dt, uint32_t fs, uint32_t bpm_min, uint32_t bpm_max){
    if (dt == 0) return false;
    uint32_t dt_min = (fs * 60u) / bpm_max;  /* 最短间期 */
    uint32_t dt_max = (fs * 60u) / bpm_min;  /* 最长间期 */
    return (dt >= dt_min) && (dt <= dt_max);
}

void hrbr_init(hrbr_t *s, uint32_t fs_hz)
{
    s->fs         = (fs_hz == 0 ? 200u : fs_hz);
    s->win_samples= s->fs * HRBR_WINDOW_SEC;

    s->dc = 0.f;
    s->smooth_hr = 0.f; s->smooth_br = 0.f;
    s->env_hr = 0.f;    s->env_br = 0.f;

    s->t = 0;
    s->above_hr = 0; s->above_br = 0;
    s->last_pk_hr = 0; s->last_pk_br = 0;
    s->sum_rr_hr = 0;  s->sum_rr_br = 0;
    s->cnt_rr_hr = 0;  s->cnt_rr_br = 0;

    /* 不应期（样本数），按上限BPM给个安全间隔 */
    uint32_t refr_hr_ms = 250u;   /* ~240 bpm 的间期 ~250ms，略安全 */
    uint32_t refr_br_ms = 1000u;  /* 呼吸至少1秒不应期，避免双峰 */
    s->refr_hr = (s->fs * refr_hr_ms) / 1000u;
    s->refr_br = (s->fs * refr_br_ms) / 1000u;

    s->win_count = 0;
    s->latest.heart_rate_bpm  = 0;
    s->latest.breath_rate_bpm = 0;
    s->latest.hr_valid = false;
    s->latest.br_valid = false;
    s->ready = 0;
}

void hrbr_reset(hrbr_t *s)
{
    hrbr_init(s, s->fs);
}

bool hrbr_process_sample(hrbr_t *s, int16_t sample)
{
    /* 1) 去直流（EMA） */
    float x = (float)sample;
    s->dc += ALPHA_DC * (x - s->dc);
    float x_ac = x - s->dc;

    /* 2) 两路平滑 */
    s->smooth_hr += ALPHA_SMOOTH_HR * (x_ac - s->smooth_hr);
    s->smooth_br += ALPHA_SMOOTH_BR * (x_ac - s->smooth_br);

    /* 3) 包络与阈值（|平滑| 的EMA） */
    float abs_hr = (s->smooth_hr >= 0.f) ? s->smooth_hr : -s->smooth_hr;
    float abs_br = (s->smooth_br >= 0.f) ? s->smooth_br : -s->smooth_br;
    s->env_hr += BETA_ENV_HR * (abs_hr - s->env_hr);
    s->env_br += BETA_ENV_BR * (abs_br - s->env_br);
    float thr_hr = THR_K_HR * s->env_hr;
    float thr_br = THR_K_BR * s->env_br;

    /* 4) 心率峰（上穿阈值 + 不应期 + 合法间期） */
    if (!s->above_hr && abs_hr > thr_hr) {
        s->above_hr = 1;
        uint32_t dt = s->t - s->last_pk_hr;
        if (s->last_pk_hr != 0u &&
            dt > s->refr_hr &&
            interval_ok(dt, s->fs, HR_MIN_BPM, HR_MAX_BPM)) {
            s->sum_rr_hr += dt;
            s->cnt_rr_hr++;
        }
        s->last_pk_hr = s->t;
    } else if (s->above_hr && abs_hr < thr_hr * HYST_RATIO) {
        s->above_hr = 0;
    }

    /* 5) 呼吸峰（同理，但节律更慢） */
    if (!s->above_br && abs_br > thr_br) {
        s->above_br = 1;
        uint32_t dt = s->t - s->last_pk_br;
        if (s->last_pk_br != 0u &&
            dt > s->refr_br &&
            interval_ok(dt, s->fs, BR_MIN_BPM, BR_MAX_BPM)) {
            s->sum_rr_br += dt;
            s->cnt_rr_br++;
        }
        s->last_pk_br = s->t;
    } else if (s->above_br && abs_br < thr_br * HYST_RATIO) {
        s->above_br = 0;
    }

    /* 6) 窗口计数与结果输出（10s） */
    s->t++;
    s->win_count++;

    if (s->win_count >= s->win_samples) {
        hrbr_result_t r = {0};
        /* 用窗口内“均值间期”估计BPM，简单稳妥 */
        if (s->cnt_rr_hr >= 3) { /* 至少3个间期更可信 */
            uint32_t mean_dt = s->sum_rr_hr / s->cnt_rr_hr;
            if (mean_dt > 0) {
                uint32_t bpm = (uint32_t)((60u * s->fs + (mean_dt/2)) / mean_dt);
                r.heart_rate_bpm = (uint16_t)clampu32(bpm, HR_MIN_BPM, 240u);
                r.hr_valid = true;
            }
        }
        if (s->cnt_rr_br >= 1) { /* 呼吸慢，1个间期也可先给估计 */
            uint32_t mean_dt = s->sum_rr_br / s->cnt_rr_br;
            if (mean_dt > 0) {
                uint32_t bpm = (uint32_t)((60u * s->fs + (mean_dt/2)) / mean_dt);
                r.breath_rate_bpm = (uint16_t)clampu32(bpm, 3u, 60u);
                r.br_valid = true;
            }
        }

        /* 输出并复位窗口累积（滤波/包络状态不清，以保持连续性） */
        s->latest = r;
        s->ready  = 1;

        s->sum_rr_hr = 0; s->cnt_rr_hr = 0;
        s->sum_rr_br = 0; s->cnt_rr_br = 0;
        s->win_count = 0;

        return true;
    }

    return false;
}
