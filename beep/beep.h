#ifndef __BEEP_H
#define __BEEP_H

#include <stdint.h>

void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_Beep(uint32_t on_ms, uint32_t off_ms);
void BEEP_Alert(void);

/* 作业：蜂鸣器三长三短交替响（非阻塞，由主循环每 10ms 调用 Tick 驱动） */
#define BEEP_PATTERN_TICK_MS    10U
#define BEEP_PATTERN_GROUPED    0U   /* 0=长短交替(长-短-长-短-长-短)；1=先三长再三短 */

void BEEP_ThreeLongThreeShort_Start(void);
void BEEP_ThreeLongThreeShort_Stop(void);
void BEEP_Pattern_Tick(void);

#endif /* __BEEP_H */

/*********************************************END OF FILE**********************/
