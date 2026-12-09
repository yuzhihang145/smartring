#ifndef __BEEP_H
#define __BEEP_H

#include <stdint.h>

void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_Beep(uint32_t on_ms, uint32_t off_ms);
void BEEP_Alert(void);

#endif /* __BEEP_H */

/*********************************************END OF FILE**********************/
