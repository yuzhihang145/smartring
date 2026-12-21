/**
  * ILI9341 TFT LCD driver for Fire "指南者" STM32F103VET6 board.
  *
  * Hardware (verified from 野火_指南者原理图_2021-3-31-01.pdf):
  *   FSMC Bank1 NORSRAM1, 16-bit bus, RS = FSMC_A16
  *   D0..D15 : PD14 PD15 PD0 PD1 PE7..PE15 PD8 PD9 PD10
  *   NE1(CS) : PD7      NOE(RD) : PD4      NWE(WR) : PD5
  *   A16(RS) : PD11     LCD_RST : PE1      LCD_BL  : PD12 (active LOW)
  *
  * Address map (A16 -> HADDR[17] on a 16-bit bus):
  *   command : 0x60000000
  *   data    : 0x60020000
  */
#include "stm32f10x.h"
#include "bsp.h"
#include "lcd.h"
#include "font.h"

/*---------------- FSMC LCD addresses ----------------*/
#define FSMC_LCD_CMD   (*(volatile uint16_t *)0x60000000UL)
#define FSMC_LCD_DATA  (*(volatile uint16_t *)0x60020000UL)

/*---------------- control pins ----------------*/
#define LCD_RST_PORT  GPIOE
#define LCD_RST_PIN   GPIO_Pin_1
#define LCD_BL_PORT   GPIOD
#define LCD_BL_PIN    GPIO_Pin_12

#define LCD_RST_LOW()  GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LCD_RST_HIGH() GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN)
/* 野火指南者 3.2 寸屏：LCD_BK 低电平点亮，高电平熄灭 */
#define LCD_BL_ON()    GPIO_ResetBits(LCD_BL_PORT, LCD_BL_PIN)
#define LCD_BL_OFF()   GPIO_SetBits(LCD_BL_PORT, LCD_BL_PIN)

/*---------------- low level ----------------*/
static void LCD_WR_REG(uint16_t reg)
{
    FSMC_LCD_CMD = reg;
}

static void LCD_WR_DATA(uint16_t data)
{
    FSMC_LCD_DATA = data;
}

static uint16_t LCD_RD_DATA(void)
{
    return FSMC_LCD_DATA;
}

/*---------------- GPIO + FSMC ----------------*/
static void LCD_GPIO_Init(void)
{
    GPIO_InitTypeDef g;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE |
                           RCC_APB2Periph_AFIO, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);

    /* FSMC data/control lines: alternate-function push-pull, 50MHz */
    g.GPIO_Mode  = GPIO_Mode_AF_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;

    /* GPIOD: D0,D1,D13,D14,D15,D2,D3, NOE, NWE, NE1, A16, NBL0/NBL1 */
    g.GPIO_Pin = GPIO_Pin_0  | GPIO_Pin_1  | GPIO_Pin_4  | GPIO_Pin_5  |
                 GPIO_Pin_7  | GPIO_Pin_8  | GPIO_Pin_9  | GPIO_Pin_10 |
                 GPIO_Pin_11 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOD, &g);

    /* GPIOE: D4..D12 */
    g.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8  | GPIO_Pin_9  | GPIO_Pin_10 |
                 GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 |
                 GPIO_Pin_15;
    GPIO_Init(GPIOE, &g);

    /* PE1 = LCD_RST, PD12 = LCD_BL : ordinary push-pull outputs */
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Pin   = LCD_BL_PIN;
    GPIO_Init(LCD_BL_PORT, &g);
    LCD_BL_OFF();               /* 拉高熄灭，避免初始化期间花屏 */

    g.GPIO_Pin   = LCD_RST_PIN;
    GPIO_Init(LCD_RST_PORT, &g);
}

static void LCD_FSMC_Init(void)
{
    FSMC_NORSRAMInitTypeDef  fsmc;
    FSMC_NORSRAMTimingInitTypeDef readTiming;
    FSMC_NORSRAMTimingInitTypeDef writeTiming;

    /* 读时序（放宽，保证稳定）——来自已验证参考代码 */
    readTiming.FSMC_AddressSetupTime      = 0x0F;
    readTiming.FSMC_AddressHoldTime       = 0x00;
    readTiming.FSMC_DataSetupTime         = 0x3F;
    readTiming.FSMC_BusTurnAroundDuration = 0x00;
    readTiming.FSMC_CLKDivision           = 0x00;
    readTiming.FSMC_DataLatency           = 0x00;
    readTiming.FSMC_AccessMode            = FSMC_AccessMode_A;

    /* 写时序（较快） */
    writeTiming.FSMC_AddressSetupTime      = 0x09;
    writeTiming.FSMC_AddressHoldTime       = 0x00;
    writeTiming.FSMC_DataSetupTime         = 0x08;
    writeTiming.FSMC_BusTurnAroundDuration = 0x00;
    writeTiming.FSMC_CLKDivision           = 0x00;
    writeTiming.FSMC_DataLatency           = 0x00;
    writeTiming.FSMC_AccessMode            = FSMC_AccessMode_A;

    fsmc.FSMC_Bank                  = FSMC_Bank1_NORSRAM1;
    fsmc.FSMC_DataAddressMux        = FSMC_DataAddressMux_Disable;
    fsmc.FSMC_MemoryType            = FSMC_MemoryType_SRAM;
    fsmc.FSMC_MemoryDataWidth       = FSMC_MemoryDataWidth_16b;
    fsmc.FSMC_BurstAccessMode       = FSMC_BurstAccessMode_Disable;
    fsmc.FSMC_AsynchronousWait      = FSMC_AsynchronousWait_Disable;
    fsmc.FSMC_WaitSignalPolarity    = FSMC_WaitSignalPolarity_Low;
    fsmc.FSMC_WrapMode              = FSMC_WrapMode_Disable;
    fsmc.FSMC_WaitSignalActive      = FSMC_WaitSignalActive_BeforeWaitState;
    fsmc.FSMC_WriteOperation        = FSMC_WriteOperation_Enable;
    fsmc.FSMC_WaitSignal            = FSMC_WaitSignal_Disable;
    fsmc.FSMC_ExtendedMode          = FSMC_ExtendedMode_Enable;
    fsmc.FSMC_WriteBurst            = FSMC_WriteBurst_Disable;
    fsmc.FSMC_ReadWriteTimingStruct = &readTiming;
    fsmc.FSMC_WriteTimingStruct     = &writeTiming;

    FSMC_NORSRAMInit(&fsmc);
    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);
}

/*---------------- ILI9341 init ----------------*/
static void LCD_Reset(void)
{
    LCD_RST_LOW();
    Delay_ms(20);
    LCD_RST_HIGH();
    Delay_ms(120);
}

static void LCD_ILI9341_Init(void)
{
    /* 初始化序列来自已验证的参考代码 bsp_ili9341.c */
    LCD_WR_REG(0xCF);
    LCD_WR_DATA(0x00); LCD_WR_DATA(0xC1); LCD_WR_DATA(0x30);

    LCD_WR_REG(0xED);
    LCD_WR_DATA(0x64); LCD_WR_DATA(0x03); LCD_WR_DATA(0x12); LCD_WR_DATA(0x81);

    LCD_WR_REG(0xE8);
    LCD_WR_DATA(0x85); LCD_WR_DATA(0x10); LCD_WR_DATA(0x7A);

    LCD_WR_REG(0xCB);
    LCD_WR_DATA(0x39); LCD_WR_DATA(0x2C); LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x34); LCD_WR_DATA(0x02);

    LCD_WR_REG(0xF7);
    LCD_WR_DATA(0x20);

    LCD_WR_REG(0xEA);
    LCD_WR_DATA(0x00); LCD_WR_DATA(0x00);

    LCD_WR_REG(0xC0);              /* Power control 1 */
    LCD_WR_DATA(0x23);
    LCD_WR_REG(0xC1);              /* Power control 2 */
    LCD_WR_DATA(0x10);
    LCD_WR_REG(0xC5);              /* VCM control 1 */
    LCD_WR_DATA(0x3E); LCD_WR_DATA(0x28);
    LCD_WR_REG(0xC7);              /* VCM control 2 */
    LCD_WR_DATA(0x86);

    /* MADCTL: 320x240 横屏, RGB 顺序（参考代码实测值 0x40） */
    LCD_WR_REG(0x36);
    LCD_WR_DATA(0x40);

    LCD_WR_REG(0x37);              /* Vertical scroll start */
    LCD_WR_DATA(0x00);

    LCD_WR_REG(0x3A);              /* Pixel format: 16-bit RGB565 */
    LCD_WR_DATA(0x55);

    LCD_WR_REG(0xB1);              /* Frame rate control */
    LCD_WR_DATA(0x00); LCD_WR_DATA(0x18);

    LCD_WR_REG(0xB6);              /* Display function control */
    LCD_WR_DATA(0x08); LCD_WR_DATA(0x82); LCD_WR_DATA(0x27);

    LCD_WR_REG(0xF2);              /* 3Gamma function disable */
    LCD_WR_DATA(0x00);
    LCD_WR_REG(0x26);              /* Gamma curve select */
    LCD_WR_DATA(0x01);

    LCD_WR_REG(0xE0);              /* Positive gamma */
    LCD_WR_DATA(0x0F); LCD_WR_DATA(0x31); LCD_WR_DATA(0x2B); LCD_WR_DATA(0x0C);
    LCD_WR_DATA(0x0E); LCD_WR_DATA(0x08); LCD_WR_DATA(0x4E); LCD_WR_DATA(0xF1);
    LCD_WR_DATA(0x37); LCD_WR_DATA(0x07); LCD_WR_DATA(0x10); LCD_WR_DATA(0x03);
    LCD_WR_DATA(0x0E); LCD_WR_DATA(0x09); LCD_WR_DATA(0x00);

    LCD_WR_REG(0xE1);              /* Negative gamma */
    LCD_WR_DATA(0x00); LCD_WR_DATA(0x0E); LCD_WR_DATA(0x14); LCD_WR_DATA(0x03);
    LCD_WR_DATA(0x11); LCD_WR_DATA(0x07); LCD_WR_DATA(0x31); LCD_WR_DATA(0xC1);
    LCD_WR_DATA(0x48); LCD_WR_DATA(0x08); LCD_WR_DATA(0x0F); LCD_WR_DATA(0x0C);
    LCD_WR_DATA(0x31); LCD_WR_DATA(0x36); LCD_WR_DATA(0x0F);

    LCD_WR_REG(0x11);              /* Sleep out */
    Delay_ms(120);
    LCD_WR_REG(0x29);              /* Display ON */
    Delay_ms(20);
}

/* Read controller ID (for diagnostics). Returns e.g. 0x9341 for ILI9341. */
uint16_t LCD_ReadID(void)
{
    uint16_t id;
    LCD_WR_REG(0xD3);
    (void)LCD_RD_DATA();           /* dummy */
    (void)LCD_RD_DATA();           /* 0x00 */
    id  = (uint16_t)(LCD_RD_DATA() << 8);
    id |= LCD_RD_DATA();
    return id;
}

void LCD_Init(void)
{
    LCD_GPIO_Init();
    LCD_FSMC_Init();
    LCD_Reset();
    LCD_ILI9341_Init();
    LCD_Clear(LCD_BLACK);          /* 先铺好黑底，再点亮背光，避免花屏 */
    LCD_BL_ON();                   /* PD12 拉低 -> 背光点亮 */
}

void LCD_BackLight(uint8_t on)
{
    if (on) LCD_BL_ON();
    else    LCD_BL_OFF();
}

/*---------------- drawing primitives ----------------*/
static void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    LCD_WR_REG(0x2A);
    LCD_WR_DATA((uint16_t)(x0 >> 8)); LCD_WR_DATA((uint16_t)(x0 & 0xFF));
    LCD_WR_DATA((uint16_t)(x1 >> 8)); LCD_WR_DATA((uint16_t)(x1 & 0xFF));
    LCD_WR_REG(0x2B);
    LCD_WR_DATA((uint16_t)(y0 >> 8)); LCD_WR_DATA((uint16_t)(y0 & 0xFF));
    LCD_WR_DATA((uint16_t)(y1 >> 8)); LCD_WR_DATA((uint16_t)(y1 & 0xFF));
    LCD_WR_REG(0x2C);
}

void LCD_Clear(uint16_t color)
{
    LCD_Fill(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1, color);
}

void LCD_Fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    uint32_t n;

    if (x0 > x1) { uint16_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { uint16_t t = y0; y0 = y1; y1 = t; }

    LCD_SetWindow(x0, y0, x1, y1);
    n = ((uint32_t)(x1 - x0) + 1UL) * ((uint32_t)(y1 - y0) + 1UL);
    while (n--)
    {
        LCD_WR_DATA(color);
    }
}

void LCD_DrawRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    LCD_DrawLineH(y0, x0, x1, color);
    LCD_DrawLineH(y1, x0, x1, color);
    LCD_DrawLineV(x0, y0, y1, color);
    LCD_DrawLineV(x1, y0, y1, color);
}

void LCD_DrawLineV(uint16_t x, uint16_t y0, uint16_t y1, uint16_t color)
{
    LCD_Fill(x, y0, x, y1, color);
}

void LCD_DrawLineH(uint16_t y, uint16_t x0, uint16_t x1, uint16_t color)
{
    LCD_Fill(x0, y, x1, y, color);
}

/*---------------- text ----------------*/
static void LCD_DrawBitmap(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                           const uint8_t *bits, uint8_t bytes_per_row,
                           uint16_t fg, uint16_t bg, uint8_t scale)
{
    uint16_t row, col;
    uint8_t  sy, sx;

    LCD_SetWindow(x, y, (uint16_t)(x + w * scale - 1),
                  (uint16_t)(y + h * scale - 1));

    for (row = 0; row < h; row++)
    {
        for (sy = 0; sy < scale; sy++)
        {
            for (col = 0; col < w; col++)
            {
                uint8_t bit = (uint8_t)((bits[row * bytes_per_row + col / 8] >>
                                         (7 - (col % 8))) & 0x01);
                for (sx = 0; sx < scale; sx++)
                {
                    LCD_WR_DATA(bit ? fg : bg);
                }
            }
        }
    }
}

void LCD_PutChar(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg)
{
    LCD_PutCharScale(x, y, ch, fg, bg, 1);
}

void LCD_PutCharScale(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg,
                      uint8_t scale)
{
    uint8_t c = (uint8_t)ch;
    if (scale == 0) scale = 1;
    if (c < 0x20 || c > 0x7F) c = ' ';
    LCD_DrawBitmap(x, y, 8, 16, g_font_ascii8x16 + (uint16_t)(c - 0x20) * 16U,
                   1, fg, bg, scale);
}

void LCD_PutStr(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
    LCD_PutStrScale(x, y, s, fg, bg, 1);
}

void LCD_PutStrScale(uint16_t x, uint16_t y, const char *s, uint16_t fg,
                     uint16_t bg, uint8_t scale)
{
    while (*s)
    {
        LCD_PutCharScale(x, y, *s++, fg, bg, scale);
        x = (uint16_t)(x + 8U * scale);
    }
}

void LCD_PutHZ(uint16_t x, uint16_t y, uint8_t hi, uint8_t lo,
               uint16_t fg, uint16_t bg)
{
    LCD_PutHZScale(x, y, hi, lo, fg, bg, 1);
}

void LCD_PutHZScale(uint16_t x, uint16_t y, uint8_t hi, uint8_t lo,
                    uint16_t fg, uint16_t bg, uint8_t scale)
{
    /* font order: 温 湿 度 工 作 时 长 学 号 于 志 航 (GBK codes) */
    static const uint16_t code_tbl[16] = {
        0xCEC2, /* 温 */
        0xCAAA, /* 湿 */
        0xB6C8, /* 度 */
        0xB9A4, /* 工 */
        0xD7F7, /* 作 */
        0xCAB1, /* 时 */
        0xB3A4, /* 长 */
        0xD1A7, /* 学 */
        0xBAC5, /* 号 */
        0xD3DA, /* 于 */
        0xD6BE, /* 志 */
        0xBABD, /* 航 */
        0xB2BD, /* 步 */
        0xCAFD, /* 数 */
        0xCDB3, /* 统 */
        0xBCC6  /* 计 */
    };
    uint16_t code = (uint16_t)(((uint16_t)hi << 8) | lo);
    uint8_t i;

    if (scale == 0) scale = 1;
    for (i = 0; i < 16; i++)
    {
        if (code_tbl[i] == code)
        {
            LCD_DrawBitmap(x, y, 16, 16, g_font_hz16 + (uint16_t)i * 32U,
                           2, fg, bg, scale);
            return;
        }
    }
    /* unknown glyph: draw a blank box so layout is preserved */
    LCD_Fill(x, y, (uint16_t)(x + 16U * scale - 1U),
             (uint16_t)(y + 16U * scale - 1U), bg);
}

void LCD_PutHZStr(uint16_t x, uint16_t y, const uint8_t *s, uint8_t count,
                  uint16_t fg, uint16_t bg)
{
    uint8_t i;
    for (i = 0; i < count; i++)
    {
        LCD_PutHZ((uint16_t)(x + (uint16_t)i * 16U), y, s[i * 2], s[i * 2 + 1], fg, bg);
    }
}

void LCD_PutHZStrScale(uint16_t x, uint16_t y, const uint8_t *s, uint8_t count,
                       uint16_t fg, uint16_t bg, uint8_t scale)
{
    uint8_t i;
    for (i = 0; i < count; i++)
    {
        LCD_PutHZScale((uint16_t)(x + (uint16_t)i * 16U * scale), y,
                       s[i * 2], s[i * 2 + 1], fg, bg, scale);
    }
}

/*********************************************END OF FILE**********************/
