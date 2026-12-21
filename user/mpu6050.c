/**
 * MPU6050 六轴 IMU 驱动（软件 I2C）+ 计步算法
 *
 * 硬件：MPU6050 模块
 *   VCC -> 3.3V，GND -> GND
 *   SCL -> PB6，SDA -> PB7（野火指南者 I2C1 引出处）
 *
 * 计步原理：
 *   每 20ms 读一次三轴加速度，合成幅值 |a| = sqrt(ax^2+ay^2+az^2)。
 *   行走时 |a| 随步伐周期性波动，用「动态阈值 + 峰值检测」识别每一步：
 *     维护一段时间内的加速度最大值/最小值作为基线，
 *     当幅值上穿 (基线中点 + 阈值) 且距上次计步 > 250ms 时记一步。
 *   这样静止抖动不会误计，跑步/快走的峰值也能识别。
 */
#include "stm32f10x.h"
#include "mpu6050.h"

/*==================== 软件 I2C 引脚（PB6=SCL, PB7=SDA）====================*/
#define I2C_PORT        GPIOB
#define I2C_CLK         RCC_APB2Periph_GPIOB
#define I2C_SCL_PIN     GPIO_Pin_6
#define I2C_SDA_PIN     GPIO_Pin_7

#define SCL_HIGH()      GPIO_SetBits(I2C_PORT, I2C_SCL_PIN)
#define SCL_LOW()       GPIO_ResetBits(I2C_PORT, I2C_SCL_PIN)
#define SDA_HIGH()      GPIO_SetBits(I2C_PORT, I2C_SDA_PIN)
#define SDA_LOW()       GPIO_ResetBits(I2C_PORT, I2C_SDA_PIN)
#define SDA_READ()      GPIO_ReadInputDataBit(I2C_PORT, I2C_SDA_PIN)

/* 粗略延时（72MHz），软件 I2C 速率约 100~200kHz */
static void i2c_delay(void)
{
    volatile uint8_t i;
    for (i = 0; i < 12; i++) { __NOP(); }
}

static void SDA_OUT(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = I2C_SDA_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_OD;   /* 开漏，配合总线外部上拉 */
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_PORT, &g);
}

static void SDA_IN(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin  = I2C_SDA_PIN;
    g.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(I2C_PORT, &g);
}

static void I2C_Start(void)
{
    SDA_OUT();
    SDA_HIGH(); SCL_HIGH(); i2c_delay();
    SDA_LOW();              i2c_delay();
    SCL_LOW();
}

static void I2C_Stop(void)
{
    SDA_OUT();
    SCL_LOW();  SDA_LOW();  i2c_delay();
    SCL_HIGH();             i2c_delay();
    SDA_HIGH();
}

/* 返回 0=收到 ACK，1=无 ACK */
static uint8_t I2C_WaitAck(void)
{
    uint8_t t = 0;
    SDA_IN();
    SCL_HIGH(); i2c_delay();
    while (SDA_READ() != 0)
    {
        if (++t > 200) { I2C_Stop(); return 1; }
        i2c_delay();
    }
    SCL_LOW();
    return 0;
}

static void I2C_Ack(void)
{
    SDA_OUT(); SDA_LOW(); SCL_HIGH(); i2c_delay(); SCL_LOW();
}
static void I2C_NoAck(void)
{
    SDA_OUT(); SDA_HIGH(); SCL_HIGH(); i2c_delay(); SCL_LOW();
}

static void I2C_SendByte(uint8_t dat)
{
    uint8_t i;
    SDA_OUT();
    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80) SDA_HIGH(); else SDA_LOW();
        dat <<= 1;
        i2c_delay();
        SCL_HIGH(); i2c_delay();
        SCL_LOW();
    }
}

static uint8_t I2C_ReadByte(void)
{
    uint8_t i, dat = 0;
    SDA_IN();
    for (i = 0; i < 8; i++)
    {
        SCL_HIGH(); i2c_delay();
        dat <<= 1;
        if (SDA_READ() != 0) dat |= 0x01;
        SCL_LOW();  i2c_delay();
    }
    return dat;
}

/*==================== MPU6050 寄存器访问 ====================*/
#define MPU6050_ADDR       0xD0   /* AD0=0 时 7 位地址 0x68，写地址 0xD0 */
#define REG_SMPLRT_DIV     0x19
#define REG_CONFIG         0x1A
#define REG_GYRO_CONFIG    0x1B
#define REG_ACCEL_CONFIG   0x1C
#define REG_ACCEL_XOUT_H   0x3B
#define REG_PWR_MGMT_1     0x6B
#define REG_WHO_AM_I       0x75

static void MPU6050_WriteReg(uint8_t reg, uint8_t dat)
{
    I2C_Start();
    I2C_SendByte(MPU6050_ADDR); I2C_WaitAck();
    I2C_SendByte(reg);          I2C_WaitAck();
    I2C_SendByte(dat);          I2C_WaitAck();
    I2C_Stop();
}

static uint8_t MPU6050_ReadReg(uint8_t reg)
{
    uint8_t dat;
    I2C_Start();
    I2C_SendByte(MPU6050_ADDR); I2C_WaitAck();
    I2C_SendByte(reg);          I2C_WaitAck();
    I2C_Start();
    I2C_SendByte(MPU6050_ADDR | 0x01); I2C_WaitAck();
    dat = I2C_ReadByte();
    I2C_NoAck();
    I2C_Stop();
    return dat;
}

uint8_t MPU6050_Probe(void)
{
    return (MPU6050_ReadReg(REG_WHO_AM_I) == 0x68U) ? 1U : 0U;
}

void MPU6050_Init(void)
{
    GPIO_InitTypeDef g;

    RCC_APB2PeriphClockCmd(I2C_CLK, ENABLE);

    /* SCL/SDA 开漏输出，总线靠模块上拉电阻拉高 */
    g.GPIO_Pin   = I2C_SCL_PIN | I2C_SDA_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_OD;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_PORT, &g);
    SCL_HIGH(); SDA_HIGH();

    /* 软件复位并唤醒 */
    MPU6050_WriteReg(REG_PWR_MGMT_1, 0x80);
    {
        volatile uint32_t d;
        for (d = 0; d < 20000; d++) { __NOP(); }
    }
    MPU6050_WriteReg(REG_PWR_MGMT_1, 0x00);   /* 唤醒，内部 8MHz 时钟 */
    MPU6050_WriteReg(REG_SMPLRT_DIV, 0x07);   /* 采样率 1kHz/(1+7)=125Hz */
    MPU6050_WriteReg(REG_CONFIG, 0x00);       /* DLPF 256Hz */
    MPU6050_WriteReg(REG_GYRO_CONFIG, 0x00);  /* 陀螺 ±250dps */
    MPU6050_WriteReg(REG_ACCEL_CONFIG, 0x00); /* 加速度 ±2g，灵敏度 16384 LSB/g */
}

void MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6], i;
    I2C_Start();
    I2C_SendByte(MPU6050_ADDR); I2C_WaitAck();
    I2C_SendByte(REG_ACCEL_XOUT_H); I2C_WaitAck();
    I2C_Start();
    I2C_SendByte(MPU6050_ADDR | 0x01); I2C_WaitAck();
    for (i = 0; i < 5; i++) { buf[i] = I2C_ReadByte(); I2C_Ack(); }
    buf[5] = I2C_ReadByte(); I2C_NoAck();
    I2C_Stop();

    *ax = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    *ay = (int16_t)(((uint16_t)buf[2] << 8) | buf[3]);
    *az = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
}

/*==================== 计步算法 ====================*/
static uint32_t s_steps = 0;

/* 幅值用平方和近似（免去开方），静止约 = 16384^2 */
static uint32_t s_amp_min, s_amp_max;
static uint8_t  s_above = 0;      /* 当前是否在阈值之上 */
static uint8_t  s_started = 0;
static uint32_t s_tick = 0;       /* 以 20ms 为单位 */
static uint32_t s_last_step_tick = 0;

void Step_Init(void)
{
    s_steps = 0;
    s_amp_min = 0xFFFFFFFFUL;
    s_amp_max = 0;
    s_above = 0;
    s_started = 0;
    s_tick = 0;
    s_last_step_tick = 0;
}

void Step_Update(void)
{
    int16_t ax, ay, az;
    int32_t dx, dy, dz;
    uint32_t amp;      /* 加速度平方和 */
    uint32_t mid, thr;

    MPU6050_ReadAccel(&ax, &ay, &az);

    /* 去除重力：各轴减去约 1g 静态偏置不可靠，直接用合成幅值的变化量检测。
       行走时合成幅值在 1g 上下波动，取平方和放大差异。 */
    dx = (int32_t)ax; dy = (int32_t)ay; dz = (int32_t)az;
    amp = (uint32_t)(dx * dx + dy * dy + dz * dz);

    s_tick++;

    if (!s_started)
    {
        s_amp_min = amp;
        s_amp_max = amp;
        s_started = 1;
        return;
    }

    /* 缓慢跟踪基线：以 0.1% 速率向当前值靠拢，抑制长时间漂移 */
    if (amp < s_amp_min) s_amp_min = amp; else s_amp_min += (amp - s_amp_min) / 1024U;
    if (amp > s_amp_max) s_amp_max = amp; else s_amp_max -= (s_amp_max - amp) / 1024U;

    mid = (s_amp_min + s_amp_max) / 2U;
    /* 阈值取动态范围的 12%，并有最小绝对值，避免静止时微小噪声误触发 */
    thr = (s_amp_max - s_amp_min) / 8U;
    {
        uint32_t min_thr = 800000UL;   /* 约 0.05g 的平方和量级 */
        if (thr < min_thr) thr = min_thr;
    }

    if (!s_above && amp > (mid + thr))
    {
        s_above = 1;
        /* 两次计步间隔至少 250ms（=12.5 个 20ms tick），防止一次步伐多次计数 */
        if ((s_tick - s_last_step_tick) >= 13U)
        {
            s_steps++;
            s_last_step_tick = s_tick;
        }
    }
    else if (s_above && amp < (mid - thr / 2U))
    {
        s_above = 0;
    }
}

uint32_t Step_GetCount(void) { return s_steps; }
void Step_Reset(void) { s_steps = 0; }
