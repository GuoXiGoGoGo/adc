#include <REGX52.H>

#define FOSC 11059200L

static unsigned int pwm_freq_hz;
static unsigned char pwm_duty_percent;
static bit pwm_output_state;

/* 快速模式（默认）：两个半周期各自装定时器，每次中断翻转 */
static unsigned int pwm_high_ticks;
static unsigned int pwm_low_ticks;

/* 慢速模式（低频）：把周期等分，用计数器分块 */
static bit pwm_is_chunked;
static unsigned int pwm_chunk_ticks;    /* 每块机器周期数 */
static unsigned int pwm_chunks_high;    /* 高电平块数 */
static unsigned int pwm_chunks_low;     /* 低电平块数 */
static unsigned int pwm_chunk_cnt;      /* 当前块计数 */

static void PWM_Update(void)
{
    unsigned long total_ticks, high_ticks, low_ticks;

    total_ticks = 921600UL / pwm_freq_hz;
    if (total_ticks < 10UL) total_ticks = 10UL;

    high_ticks = total_ticks * pwm_duty_percent / 100;
    low_ticks  = total_ticks - high_ticks;

    if (pwm_duty_percent == 0) {
        pwm_is_chunked = 0;
        pwm_high_ticks = 0;
        pwm_low_ticks  = (unsigned int)(total_ticks > 65535UL ? 65535UL : total_ticks);
        return;
    }
    if (pwm_duty_percent == 100) {
        pwm_is_chunked = 0;
        pwm_high_ticks = (unsigned int)(total_ticks > 65535UL ? 65535UL : total_ticks);
        pwm_low_ticks  = 0;
        return;
    }

    if (total_ticks <= 65535UL) {
        /* 高频：原方式，每次中断翻转 */
        pwm_is_chunked = 0;
        pwm_high_ticks = (unsigned int)high_ticks;
        pwm_low_ticks  = (unsigned int)low_ticks;
    } else {
        /* 低频：分块方式 */
        unsigned long chunk, N;
        unsigned long hl;

        pwm_is_chunked = 1;

        /* 每块大小 ≈ 周期/100，保证至少 100 块，但不超过 60000 个机器周期 */
        chunk = total_ticks / 100UL;
        if (chunk > 60000UL) chunk = 60000UL;
        if (chunk < 10UL)    chunk = 10UL;

        pwm_chunk_ticks = (unsigned int)chunk;

        /* 总块数（四舍五入） */
        N = (total_ticks + (chunk >> 1)) / chunk;
        if (N > 65535UL) N = 65535UL;

        /* 按比例分配高/低块数 */
        hl = (high_ticks * N + (total_ticks >> 1)) / total_ticks;
        pwm_chunks_high = (unsigned int)hl;
        pwm_chunks_low  = (unsigned int)N - pwm_chunks_high;

        if (pwm_chunks_high == 0) pwm_chunks_high = 1;
        if (pwm_chunks_low  == 0) pwm_chunks_low  = 1;
    }
}

void Timer0_ISR(void) interrupt 1
{
    TF0 = 0;

    if (pwm_is_chunked) {
        /* 慢速分块模式：每块用相同定时值，计满才翻转 */
        if (pwm_chunk_cnt == 0) {
            if (pwm_output_state == 0) {
                P1_0 = 1;
                pwm_output_state = 1;
                pwm_chunk_cnt = pwm_chunks_high;
            } else {
                P1_0 = 0;
                pwm_output_state = 0;
                pwm_chunk_cnt = pwm_chunks_low;
            }
        }
        if (pwm_chunk_cnt > 0) {
            pwm_chunk_cnt--;
        }
        TH0 = (65536 - pwm_chunk_ticks) >> 8;
        TL0 = (65536 - pwm_chunk_ticks) & 0xFF;
    } else {
        /* 快速模式：每次中断翻转，装不同定时值 */
        if (pwm_output_state == 0) {
            P1_0 = 1;
            pwm_output_state = 1;
            if (pwm_high_ticks > 0) {
                TH0 = (65536 - pwm_high_ticks) >> 8;
                TL0 = (65536 - pwm_high_ticks) & 0xFF;
            } else {
                TR0 = 0;
                P1_0 = 0;
            }
        } else {
            P1_0 = 0;
            pwm_output_state = 0;
            if (pwm_low_ticks > 0) {
                TH0 = (65536 - pwm_low_ticks) >> 8;
                TL0 = (65536 - pwm_low_ticks) & 0xFF;
            } else {
                TR0 = 0;
                P1_0 = 1;
            }
        }
    }
}

void PWM_Init(void)
{
    TMOD &= 0xF0;
    TMOD |= 0x01;

    pwm_freq_hz = 1000;
    pwm_duty_percent = 50;
    pwm_output_state = 0;
    pwm_is_chunked = 0;
    pwm_chunk_cnt = 0;

    PWM_Update();

    P1_0 = 0;

    if (pwm_is_chunked) {
        if (pwm_chunks_low > 0 && pwm_chunk_ticks > 0) {
            pwm_chunk_cnt = pwm_chunks_low;
            TH0 = (65536 - pwm_chunk_ticks) >> 8;
            TL0 = (65536 - pwm_chunk_ticks) & 0xFF;
        } else {
            TR0 = 0;
            return;
        }
    } else {
        if (pwm_low_ticks > 0) {
            TH0 = (65536 - pwm_low_ticks) >> 8;
            TL0 = (65536 - pwm_low_ticks) & 0xFF;
        } else if (pwm_duty_percent == 100) {
            P1_0 = 1;
            TR0 = 0;
            return;
        } else {
            TR0 = 0;
            return;
        }
    }

    TR0 = 1;
    ET0 = 1;
    EA = 1;
}

void PWM_SetFreq(unsigned int freq_hz)
{
    if (freq_hz > 5000) {
        freq_hz = 5000;
    }
    /* 移除最低频率限制 */
    if (freq_hz == 0) freq_hz = 1;
    pwm_freq_hz = freq_hz;
    PWM_Update();

    if (TR0 == 0 && (pwm_duty_percent > 0 && pwm_duty_percent < 100)) {
        TR0 = 1;
        pwm_output_state = 0;
        P1_0 = 0;

        if (pwm_is_chunked) {
            pwm_chunk_cnt = pwm_chunks_low;
            if (pwm_chunk_ticks > 0) {
                TH0 = (65536 - pwm_chunk_ticks) >> 8;
                TL0 = (65536 - pwm_chunk_ticks) & 0xFF;
            }
        } else {
            if (pwm_low_ticks > 0) {
                TH0 = (65536 - pwm_low_ticks) >> 8;
                TL0 = (65536 - pwm_low_ticks) & 0xFF;
            }
        }
    }
}

void PWM_SetDuty(unsigned char duty_percent)
{
    if (duty_percent > 100) {
        duty_percent = 100;
    }
    pwm_duty_percent = duty_percent;
    PWM_Update();

    if (duty_percent == 0) {
        TR0 = 0;
        P1_0 = 0;
        return;
    }
    if (duty_percent == 100) {
        TR0 = 0;
        P1_0 = 1;
        return;
    }

    if (TR0 == 0) {
        TR0 = 1;
        pwm_output_state = 0;
        P1_0 = 0;

        if (pwm_is_chunked) {
            pwm_chunk_cnt = pwm_chunks_low;
            if (pwm_chunk_ticks > 0) {
                TH0 = (65536 - pwm_chunk_ticks) >> 8;
                TL0 = (65536 - pwm_chunk_ticks) & 0xFF;
            }
        } else {
            if (pwm_low_ticks > 0) {
                TH0 = (65536 - pwm_low_ticks) >> 8;
                TL0 = (65536 - pwm_low_ticks) & 0xFF;
            }
        }
    }
}
