/**
  * 主入口：一个工程包含四个作业，用 HOMEWORK_SEL 选择要运行的作业
  *
  * 作业选择（改 bsp.h 里的 HOMEWORK_SEL 数字即可）：
  *   1 = 蜂鸣器 短短长
  *   2 = 蜂鸣器 三长三短交替响
  *   3 = 按键控制 LED + 蜂鸣器响/停（轮询）
  *   4 = 按键控制 LED + 蜂鸣器响/停（外部中断 + 定时器）
  *   5 = SysTick 精准控制红绿蓝三色循环(500ms) + 串口命令控制
  *   6 = DHT11 温湿度检测(PB9) + 串口发 1 返回温湿度
  *   7 = FSMC LCD 分屏显示温湿度/工作时长/学号（默认）
  */
#include "bsp.h"

void Homework1_Run(void);
void Homework2_Run(void);
void Homework3_Run(void);
void Homework4_Run(void);
void Homework5_Run(void);
void Homework6_Run(void);
void Homework7_Run(void);

int main(void)
{
#if   (HOMEWORK_SEL == 1)
    Homework1_Run();
#elif (HOMEWORK_SEL == 2)
    Homework2_Run();
#elif (HOMEWORK_SEL == 3)
    Homework3_Run();
#elif (HOMEWORK_SEL == 4)
    Homework4_Run();
#elif (HOMEWORK_SEL == 5)
    Homework5_Run();
#elif (HOMEWORK_SEL == 6)
    Homework6_Run();
#else
    Homework7_Run();
#endif

    while (1);
}

/*********************************************END OF FILE**********************/
