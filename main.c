#include <REGX52.H>
#include <string.h>
#include "ADC.h"
#include "UART.h"
#include "Delay.h"
#include "PWM.h"

// 发送字符串
static void SendStr(unsigned char *str)
{
    while (*str) {
        UART_SendByte(*str++);
    }
}

// 发送无符号整数
static void SendUint(unsigned int val)
{
    unsigned char buf[6];
    unsigned char i = 0;
    if (val == 0) {
        UART_SendByte('0');
        return;
    }
    while (val > 0 && i < sizeof(buf)) {
        buf[i++] = (val % 10) + '0';
        val /= 10;
    }
    while (i > 0) {
        UART_SendByte(buf[--i]);
    }
}

void ParseCommand(unsigned char *cmd)
{
    unsigned int val = 0;
    unsigned char i = 5;

    if (strncmp((char*)cmd, "Freq=", 5) == 0) {
        while (cmd[i] >= '0' && cmd[i] <= '9') {
            val = val * 10 + (cmd[i] - '0');
            i++;
        }
        PWM_SetFreq(val);
        SendStr("Freq set to ");
        SendUint(val);
        SendStr(" Hz\n");
    }
    else if (strncmp((char*)cmd, "Duty=", 5) == 0) {
        while (cmd[i] >= '0' && cmd[i] <= '9') {
            val = val * 10 + (cmd[i] - '0');
            i++;
        }
        PWM_SetDuty(val);
        SendStr("Duty set to ");
        SendUint(val);
        SendStr("%\n");
    }
}

void main(void)
{
    unsigned int adc_aux;
    xdata unsigned char cmdBuffer[32];

    UART_Init();
    PWM_Init();

    while (1)
    {
        if (UART_GetCommand(cmdBuffer, sizeof(cmdBuffer)))
        {
            ParseCommand(cmdBuffer);
        }

        adc_aux = XPT2046_ReadAD(0xE4);

        SendUint(adc_aux);
        UART_SendByte('\n');

        Delay(100);
    }
}
