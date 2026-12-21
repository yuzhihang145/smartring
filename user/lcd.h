#ifndef __LCD_H
#define __LCD_H

#include <stdint.h>

/* ILI9341 driven by FSMC Bank1 NORSRAM1 (16-bit, RS = A16)
 * Landscape mode: 320 (x) x 240 (y)
 */
#define LCD_WIDTH   320
#define LCD_HEIGHT  240

/* RGB565 colours */
#define LCD_BLACK   0x0000
#define LCD_WHITE   0xFFFF
#define LCD_BLUE    0x001F
#define LCD_RED     0xF800
#define LCD_GREEN   0x07E0
#define LCD_CYAN    0x07FF
#define LCD_YELLOW  0xFFE0
#define LCD_GRAY    0x8410

void LCD_Init(void);
void LCD_BackLight(uint8_t on);   /* 1=点亮(低电平), 0=熄灭 */
uint16_t LCD_ReadID(void);
void LCD_Clear(uint16_t color);
void LCD_Fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_DrawRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_DrawLineV(uint16_t x, uint16_t y0, uint16_t y1, uint16_t color);
void LCD_DrawLineH(uint16_t y, uint16_t x0, uint16_t x1, uint16_t color);

/* ASCII 8x16 (scale: 1=8x16, 2=16x32, 3=24x48 ...) */
void LCD_PutChar(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg);
void LCD_PutCharScale(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg,
                      uint8_t scale);
void LCD_PutStr(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg);
void LCD_PutStrScale(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg,
                     uint8_t scale);

/* Chinese 16x16, given as two GBK bytes */
void LCD_PutHZ(uint16_t x, uint16_t y, uint8_t hi, uint8_t lo, uint16_t fg, uint16_t bg);
void LCD_PutHZScale(uint16_t x, uint16_t y, uint8_t hi, uint8_t lo, uint16_t fg,
                    uint16_t bg, uint8_t scale);
void LCD_PutHZStr(uint16_t x, uint16_t y, const uint8_t *s, uint8_t count,
                  uint16_t fg, uint16_t bg);
void LCD_PutHZStrScale(uint16_t x, uint16_t y, const uint8_t *s, uint8_t count,
                       uint16_t fg, uint16_t bg, uint8_t scale);

#endif /* __LCD_H */
