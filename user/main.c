#include "beep.h"
#include "delay.h"
#include "key.h"
#include "led.h"

#define LOOP_DELAY_MS      10U
#define COLOR_INTERVAL_MS  300U
#define COLOR_STEPS        (COLOR_INTERVAL_MS / LOOP_DELAY_MS)

static const LED_Name_TypeDef led_colors[] = {LED_G, LED_B, LED_R};

/**
  * @brief  主函数
  *
  * KEY1：控制 LED 亮灭，上电初始点亮；点亮时按 绿→蓝→红 循环
 * KEY2：控制蜂鸣器“三长三短交替响”，按下开始，再次按下停止
 *
 * 说明：全程不使用 TIM/SysTick 定时器，延时均为软件循环
  */
int main(void)
{
    uint8_t led_on = 1;
    uint8_t beep_on = 0;
    uint8_t color_index = 0;
    uint16_t color_cnt = 0;

    BEEP_Init();
    LED_Init();
    KEY_Init();

    LED_Off(LED_ALL);
    LED_On(led_colors[color_index]);   /* 初始绿色亮 */
    BEEP_Off();                        /* 初始不响 */

    while (1)
    {
        /* KEY1：翻转 LED 亮灭 */
        if (KEY1_IsPressed())
        {
            Delay_ms(20);
            if (KEY1_IsPressed())
            {
                while (KEY1_IsPressed());

                led_on = !led_on;

                if (led_on)
                {
                    color_index = 0;
                    color_cnt = 0;
                    LED_Off(LED_ALL);
                    LED_On(led_colors[color_index]);
                }
                else
                {
                    LED_Off(LED_ALL);
                }
            }
        }

        /* KEY2：翻转蜂鸣器 */
        if (KEY2_IsPressed())
        {
            Delay_ms(20);
            if (KEY2_IsPressed())
            {
                while (KEY2_IsPressed());

                beep_on = !beep_on;
                if (beep_on)
                {
                    BEEP_ThreeLongThreeShort_Start();
                }
                else
                {
                    BEEP_ThreeLongThreeShort_Stop();
                }
            }
        }

        /* LED 点亮时，绿→蓝→红循环，每次只亮一种颜色 */
        if (led_on)
        {
            color_cnt++;
            if (color_cnt >= COLOR_STEPS)
            {
                color_cnt = 0;
                color_index = (uint8_t)((color_index + 1U) % 3U);

                LED_Off(LED_ALL);
                LED_On(led_colors[color_index]);
            }
        }

        /* 驱动蜂鸣器“三长三短交替响”节拍（非阻塞） */
        BEEP_Pattern_Tick();

        Delay_ms(LOOP_DELAY_MS);
    }
}

/*********************************************END OF FILE**********************/
