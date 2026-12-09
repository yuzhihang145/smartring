/**
  * 主入口：一个工程包含三个作业，用 HOMEWORK_SEL 选择要运行的作业
  *
  * 作业选择（改下面这个数字即可）：
  *   1 = 蜂鸣器 短短长
  *   2 = 蜂鸣器 三长三短交替响
  *   3 = 按键控制 LED + 按键2 控制蜂鸣器响/停（默认）
  */
#include "bsp.h"

#define HOMEWORK_SEL  3

void Homework1_Run(void);
void Homework2_Run(void);
void Homework3_Run(void);

int main(void)
{
#if   (HOMEWORK_SEL == 1)
    Homework1_Run();
#elif (HOMEWORK_SEL == 2)
    Homework2_Run();
#else
    Homework3_Run();
#endif

    while (1);
}

/*********************************************END OF FILE**********************/
