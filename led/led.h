#ifndef __LED_H
#define __LED_H

typedef enum
{
    LED_G = 0,
    LED_B,
    LED_R,
    LED_ALL
} LED_Name_TypeDef;

void LED_Init(void);
void LED_On(LED_Name_TypeDef led);
void LED_Off(LED_Name_TypeDef led);
void LED_Toggle(LED_Name_TypeDef led);

#endif /* __LED_H */

/*********************************************END OF FILE**********************/
