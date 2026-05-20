#include <REGX52.H>

/* 晶振频率 (Hz) */
#define FOSC 11059200L

/* 机器周期数 = 12 / FOSC 秒，这里直接计算每个周期所需的机器周期数 */
/* 公式：周期机器周期数 = (FOSC / 12) / 频率 = (FOSC / 12) / freq */



static unsigned int pwm_freq_hz;
static unsigned char pwm_duty_percent;
static bit pwm_output_state;        //用这个可以防干扰
static unsigned int pwm_high_ticks;
static unsigned int pwm_low_ticks;

/**
 * @brief 根据频率和占空比更新定时器计数值
 */
static void PWM_Update(void)
{
    unsigned long period_ticks;   /* 一个周期所需的机器周期数 */
    unsigned int high_ticks, low_ticks;

    /* 计算周期机器周期数 = (FOSC / 12) / freq_hz */
    /* 为了避免浮点，先做除法：period_ticks = (FOSC / 12) / freq_hz */
    /* 注意 (FOSC/12) = 921600 */
    period_ticks = 921600UL / pwm_freq_hz;

    /* 范围限制 */
    if (period_ticks > 65535UL) {
        period_ticks = 65535UL;
    }
    if (period_ticks < 10UL) {
        period_ticks = 10UL;
    }

    /* 高电平机器周期数 = period_ticks * duty / 100 */
    high_ticks = (unsigned int)((period_ticks * pwm_duty_percent) / 100UL);
    low_ticks  = (unsigned int)period_ticks - high_ticks;

    /* 边界处理 */
    if (pwm_duty_percent == 0) {
        high_ticks = 0;
        low_ticks  = (unsigned int)period_ticks;
    } else if (pwm_duty_percent == 100) {
        high_ticks = (unsigned int)period_ticks;
        low_ticks  = 0;
    }

    pwm_high_ticks = high_ticks;
    pwm_low_ticks  = low_ticks;
}

/**
 * @brief 定时器0中断服务函数（产生 PWM）
 */
void Timer0_ISR(void) interrupt 1
{
    TF0 = 0;    /* 清除中断标志 */

    if (pwm_output_state == 0) {
        /* 当前低电平，切换到高电平 */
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
        /* 当前高电平，切换到低电平 */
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

/**
 * @brief 初始化 PWM 模块
 */
void PWM_Init(void)
{
    /* 定时器0，模式1（16位） */
    TMOD &= 0xF0;
    TMOD |= 0x01;

    /* 默认值 */
    pwm_freq_hz = 1000;
    pwm_duty_percent = 50;
    pwm_output_state = 0;

    PWM_Update();

    /* 初始输出低电平，先装载低电平时间 */
    P1_0 = 0;
    if (pwm_low_ticks > 0) {
        TH0 = (65536 - pwm_low_ticks) >> 8;
        TL0 = (65536 - pwm_low_ticks) & 0xFF;
    } else if (pwm_duty_percent == 100) {
        /* 占空比100%，直接高电平，关闭定时器 */
        P1_0 = 1;
        TR0 = 0;
        return;
    } else {
        /* 不可能走到这里，但保证不崩溃 */
        TR0 = 0;
        return;
    }
    //这一串if是防御性编程

    TR0 = 1;
    ET0 = 1;
    EA = 1;
}

/**
 * @brief 设置 PWM 频率（单位：Hz）
 */
void PWM_SetFreq(unsigned int freq_hz)
{
    if (freq_hz < 10) {
        freq_hz = 10;
    }
    if (freq_hz > 5000) {
        freq_hz = 5000;
    }
    pwm_freq_hz = freq_hz;
    PWM_Update();

    /* 如果定时器因边界条件关闭，重新启动 */
    if (TR0 == 0 && (pwm_duty_percent > 0 && pwm_duty_percent < 100)) {
        TR0 = 1;
        pwm_output_state = 0;
        P1_0 = 0;
        if (pwm_low_ticks > 0) {
            TH0 = (65536 - pwm_low_ticks) >> 8;
            TL0 = (65536 - pwm_low_ticks) & 0xFF;
        }
    }
}

/**
 * @brief 设置占空比（0 ~ 100）
 */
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

    /* 恢复定时器（如果之前关闭） */
    if (TR0 == 0) {
        TR0 = 1;
        pwm_output_state = 0;
        P1_0 = 0;
        if (pwm_low_ticks > 0) {
            TH0 = (65536 - pwm_low_ticks) >> 8;
            TL0 = (65536 - pwm_low_ticks) & 0xFF;
        }
    }
}