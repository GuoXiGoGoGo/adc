#include <REGX52.H>

// 根据你的实际硬件连接修改引脚定义！
sbit XPT2046_DIN  = P3^4;   // 数据输入引脚 (主出从入
sbit XPT2046_CS   = P3^5;   // 片选引脚
sbit XPT2046_DCLK = P3^6;   // 时钟引脚
sbit XPT2046_DOUT = P3^7;   // 数据输出引脚 (主入从出)

/**
 * @brief 从XPT2046读取一次ADC转换结果
 * @param command 要发送的8位命令字 (例如 0x94, 0xDC, 0xAC)
 * @return unsigned int 12位ADC转换结果 (范围: 0-4095)
 */
unsigned int XPT2046_ReadAD(unsigned char command) {
    unsigned char i;
    unsigned int adcValue = 0;
    
    // 1. 拉低CS，开始通信
    XPT2046_CS = 0;
    
    // 2. 发送8位命令字 (高位先发)
    for (i = 0; i < 8; i++) {
        XPT2046_DCLK = 0; // 时钟拉低
        // 将命令字的最高位放到DIN线上
        XPT2046_DIN = (command & 0x80) ? 1 : 0;
        // 将命令字左移，准备发送下一位
        command <<= 1;
        
        XPT2046_DCLK = 1; // 产生一个上升沿，让芯片读取DIN上的数据
    }
    
    // 发送完8位命令后，等待转换完成
    for (i = 0; i < 10; i++);   // 简单延时约 10μs @12MHz
    
    // 4. 读取12位转换结果
    for (i = 0; i < 12; i++) {
        adcValue <<= 1; // 先左移一位，为读取新位腾出空间
        XPT2046_DCLK = 0; // 时钟拉低，准备读取
        XPT2046_DCLK = 1; // 产生一个上升沿，芯片会在此时输出数据
        
        // 从DOUT引脚读取当前位，并放到adcValue的最低位
        if (XPT2046_DOUT) adcValue |= 0x0001;
        // 循环继续，进行下一位的读取
    }
    
    // 5. 拉高CS，结束通信
    XPT2046_CS = 1;
    
    return adcValue;
}