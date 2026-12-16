# FreeRTOS 五任务管理系统（STM32F103 + HAL）

基于 STM32F103C8T6（Blue Pill）的 FreeRTOS 工程，同时调度 **LED、BEEP、KEY、USART、DHT11** 五个任务，并通过队列和任务通知实现任务间通信。

## 一、功能与任务划分

| 任务 | 优先级 | 栈深(字) | 功能 | 通信方式 |
|------|--------|----------|------|----------|
| LED_Task | 2 | 128 | 上电后 500ms 闪烁；可被串口命令切换为常亮/常灭 | 接收任务通知 |
| BEEP_Task | 3 | 128 | 阻塞等待按键事件，短按响 100ms，长按响 500ms | 从 `g_keyQueue` 接收 |
| KEY_Task | 3 | 128 | 10ms 扫描 PA0 按键，20ms 消抖，区分短按/长按 | 向 `g_keyQueue` 发送 |
| USART_Task | 4 | 256 | 串口命令解析 + 温湿度打印；中断收字节入队 | 从 `g_uartRxQueue`、`g_dhtQueue` 接收；向 LED/DHT 发通知 |
| DHT_Task | 2 | 256 | 2s 周期采集温湿度，校验后入队；收到通知立即采集 | 向 `g_dhtQueue` 发送；接收任务通知 |

数据流：

```
KEY 任务 --[g_keyQueue]--> BEEP 任务
DHT11 任务 --[g_dhtQueue]--> USART 任务 --> 串口打印
串口中断 --[g_uartRxQueue]--> USART 任务 --[任务通知]--> LED 任务 / DHT11 任务
```

## 二、硬件连接

| 模块 | STM32 引脚 | 说明 |
|------|-----------|------|
| 板载 LED | PC13 | 低电平点亮（Blue Pill 默认） |
| 有源蜂鸣器 | PB12 | 模块为低电平触发时，改 `app_config.h` 中 `BEEP_ON_STATE` / `BEEP_OFF_STATE` |
| 独立按键 | PA0 | 按下为高，使用内部下拉；若你的按键按下为低，改 `KEY_PRESSED_STATE` |
| DHT11 DATA | PA1 | **必须外接 4.7kΩ 上拉电阻到 3.3V** |
| USART1 TX | PA9 | 接 USB-TTL 的 RX |
| USART1 RX | PA10 | 接 USB-TTL 的 TX |
| GND | GND | 共地 |

串口参数：**115200, 8-N-1**。

## 三、工程集成步骤

本目录只包含应用层源码。HAL 固件库和 FreeRTOS 内核源码需要从 STM32CubeF1 固件包或 CubeMX 获取。

1. 用 STM32CubeMX 新建 F103C8T6 工程：
   - 打开 HSE（8MHz 外部晶振），系统时钟配置 72MHz。
   - USART1：PA9/PA10，115200-8-N-1，使能 NVIC 中断。
   - 选择 **FreeRTOS** 中间件（CMSIS_V1 或 V2 均可，本工程用原生 API），版本建议 FreeRTOS 10.x。
   - 若 CubeMX 自动生成了 `freertos.c` 和默认任务，请删除或注释掉其中的任务创建代码，避免与本工程冲突。
2. 将本目录 `Core/Inc` 下所有 `.h` 和 `Core/Src` 下所有 `.c` 复制到你的工程对应目录。
3. 用本工程的 `FreeRTOSConfig.h` 替换 CubeMX 生成的同名文件（或按本文件核对关键配置）。
4. 如果 CubeMX 生成的 `stm32f1xx_it.c` 中定义了 `SVC_Handler` / `PendSV_Handler` / `SysTick_Handler`，**必须删除这三个函数**，因为 `FreeRTOSConfig.h` 已将它们映射给内核。
5. 确认 `stm32f1xx_hal_conf.h` 中启用了 `HAL_UART_MODULE_ENABLED`、`HAL_GPIO_MODULE_ENABLED`、`HAL_RCC_MODULE_ENABLED`。
6. 编译下载，打开串口助手，复位开发板。

## 四、串口命令

输入命令后按回车（支持 `\r` 或 `\n` 结尾）：

| 命令 | 功能 |
|------|------|
| `H` | 显示帮助 |
| `L` | 循环切换 LED 模式：闪烁 → 常亮 → 常灭 |
| `B` | 蜂鸣器响 300ms |
| `T` | 立即触发一次 DHT11 采集（否则 2s 自动采集） |
| `K` | 模拟一次按键事件（用于无硬件时测试蜂鸣器） |

正常运行时串口每 2 秒输出一次：

```
[DHT11] Temp = 26.0 C, Hum = 58.0 %
```

## 五、关键实现说明

- **DHT11 微秒时序**：使用 Cortex-M3 的 DWT 周期计数器 `DWT->CYCCNT` 实现精确 us 延时，不占用 SysTick。起始信号（20ms）在临界区外，响应检测和 40bit 数据读取（约 4ms）在临界区内，避免被任务切换打断。
- **HAL 时基**：FreeRTOS 接管 SysTick 后，通过 `vApplicationTickHook()` 调用 `HAL_IncTick()`，保证 `HAL_UART_Transmit` 超时和 `HAL_Delay` 正常工作。
- **中断安全**：串口接收回调中使用 `xQueueSendFromISR`，并用 `portYIELD_FROM_ISR` 触发上下文切换。USART1 中断抢占优先级设为 5，满足 FreeRTOS 对调用 API 的中断优先级要求（≥ `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`）。
- **栈与堆**：`configTOTAL_HEAP_SIZE = 12KB`（F103C8T6 共 20KB RAM），五个任务栈合计约 3.8KB。若自行增加功能，注意调大堆并关注 `configCHECK_FOR_STACK_OVERFLOW` 钩子打印。

## 六、文件清单

```
Core/Inc/
  app_config.h         全局引脚定义、句柄、队列、数据类型
  FreeRTOSConfig.h     FreeRTOS 内核配置
  main.h               主头文件
  stm32f1xx_it.h       中断声明
  task_led.h / task_beep.h / task_key.h / task_usart.h / task_dht11.h
Core/Src/
  main.c               时钟/GPIO/串口初始化，创建队列与五个任务
  app_config.c         队列创建、任务创建、钩子函数
  task_led.c           LED 任务
  task_beep.c          蜂鸣器任务
  task_key.c           按键扫描任务
  task_usart.c         串口任务 + 接收回调 + 打印函数
  task_dht11.c         DHT11 驱动与采集任务
  stm32f1xx_it.c       中断服务程序
README.md             本说明
```
