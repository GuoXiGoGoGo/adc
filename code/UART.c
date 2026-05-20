#include <REGX52.H>
/**
  * @brief  串口初始化  
  * @param  无
  * @retval 无
  */

#define RX_BUFFER_SIZE 64
xdata unsigned char UART_RxBuffer[RX_BUFFER_SIZE];
unsigned char UART_RxIndex = 0;
bit UART_RxComplete = 0;   // 收到完整行标志

void UART_Init()
{
    SCON = 0x50;       // 模式1，允许接收
    PCON = 0x00;
    TMOD &= 0x0F;
    TMOD |= 0x20;
    TH1 = 0xFD;        // 9600 @11.0592MHz
    TL1 = 0xFD;
    TR1 = 1;
    TI = 1;
    ES = 1;            // 使能串口中断
    EA = 1;

    PS = 1;        // 设置串口中断为高优先级
}


//printf重定向
//串口发送数据直接用printf就行
char putchar(char c) {
    while (!TI);
    TI = 0;
    SBUF = c;
    return c;
}

/**
  * @brief  串口发送一个字节数据
  * @param  TByte，要发送的一个字节数据
  * @retval 无
  */
void UART_SendByte(unsigned char TByte)
{
	SBUF = TByte;
	while(TI == 0);
	TI = 0;
}

unsigned char UART_ReceiveByte(void)
{
    while (!RI);
    RI = 0;
    return SBUF;
}

// 串口中断服务函数
void UART_ISR(void) interrupt 4
{
    unsigned char rx;
    if (RI)
    {
        RI = 0;
        rx = SBUF;
        
        // 将接收到的字符存入缓冲区（忽略回显等）
        if (UART_RxIndex < RX_BUFFER_SIZE - 1)
        {
            if (rx == '\n' || rx == '\r')
            {
                // 收到行结束符，设置标志
                UART_RxBuffer[UART_RxIndex] = '\0';  // 字符串结束
                UART_RxComplete = 1;
                UART_RxIndex = 0;
            }
            else if (rx >= 0x20) // 可打印字符
            {
                UART_RxBuffer[UART_RxIndex++] = rx;
            }
        }
        else
        {
            // 缓冲区溢出，重置
            UART_RxIndex = 0;
        }
    }
}

// 获取接收到的命令字符串（非阻塞）
bit UART_GetCommand(unsigned char *buffer, unsigned char maxLen)
{
  unsigned char i = 0;
  if (UART_RxComplete)
  {
      UART_RxComplete = 0;
      // 复制命令到用户缓冲区
      while (i < maxLen-1 && UART_RxBuffer[i] != '\0')
      {
          buffer[i] = UART_RxBuffer[i];
          i++;
      }
      buffer[i] = '\0';
      return 1;
  }
  return 0;
}
