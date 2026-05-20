#ifndef __UART_H
#define __UART_H

void UART_Init();
void UART_SendByte(unsigned char TByte);
unsigned char UART_ReceiveByte(void);
bit UART_GetCommand(unsigned char *buffer, unsigned char maxLen);  // 新增

#endif