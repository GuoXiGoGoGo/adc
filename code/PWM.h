#ifndef __PWM_H
#define __PWM_H

// 初始化 PWM（使用定时器0）
void PWM_Init(void);

// 设置频率（单位：Hz），范围 10 ~ 5000（受晶振和定时器位数限制）
void PWM_SetFreq(unsigned int freq_hz);

// 设置占空比（单位：百分比，0 ~ 100）
void PWM_SetDuty(unsigned char duty_percent);

#endif