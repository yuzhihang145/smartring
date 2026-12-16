# FreeRTOS 主任务 + 五子任务调度（STM32F103 + HAL）

基于野火 STM32F103VET6 的 FreeRTOS 工程：**1 个主任务 + 5 个子任务**。
主任务按 10ms 时间片轮转唤醒子任务，每个子任务被唤醒后执行一次步进即交还 CPU。

## 一、调度架构

主任务（MAIN，优先级 4）循环执行，每次唤醒一个子任务后延时 10ms：

```
MAIN: 通知LED ->10ms-> 通知BEEP ->10ms-> 通知KEY ->10ms-> 通知USART ->10ms-> 通知DHT ->10ms-> 循环
```

子任务平时阻塞在 `ulTaskNotifyTake()`，被主任务通知后运行一个步进，随即重新阻塞。
调度周期 = 5 × 10ms = 50ms，即每个子任务每 50ms 获得一次执行机会。

| 任务 | 优先级 | 功能 | 触发方式 |
|------|--------|------|----------|
| MAIN_Task | 4 | 10ms 时间片轮转调度 | 系统节拍 |
| LED_Task | 2 | 三色灯循环/单色 | 主任务通知 + 串口命令 |
| BEEP_Task | 2 | 按键蜂鸣器（短按100ms/长按500ms） | 主任务通知 + 按键队列 |
| KEY_Task | 2 | 按键扫描、消抖、长短按识别 | 主任务通知 |
| USART_Task | 3 | 串口命令解析、接收字节处理 | 主任务通知 + 接收中断 |
| DHT_Task | 2 | 每 2s 采集温湿度并串口打印 | 主任务通知 |

数据流：

```
KEY  --[g_keyQueue]-->   BEEP
UART IRQ --[g_uartRxQueue]--> USART --[全局标志]--> LED / DHT
DHT11 --[DHT11_Read]--> USART 打印
```

## 二、硬件连接（野火 F103VET6）

| 模块 | 引脚 | 说明 |
|------|------|------|
| DHT11 VCC | 3.3V | 供电接 3.3V |
| DHT11 DATA | PE6 | 单总线数据线 |
| DHT11 GND | GND | 共地 |
| RGB LED | PB0绿 / PB1蓝 / PB5红 | 低电平点亮 |
| 蜂鸣器 | PA8 | 高电平响（低触发模块请改 app_config.h） |
| 按键 KEY1 | PA0 | 按下为高，内部下拉 |
| USART1 TX/RX | PA9 / PA10 | 115200-8-N-1 |

DHT11 数据线需要上拉：模块自带上拉则无需外接；裸传感器请在 PE6 与 3.3V 间加 4.7kΩ。

## 三、串口命令（输入后回车）

| 命令 | 功能 |
|------|------|
| `H` | 帮助 |
| `0` | 三色灯循环（红→绿→蓝，500ms 切换） |
| `1` / `2` / `3` | 红 / 绿 / 蓝 常亮 |
| `4` | 全灭 |
| `B` | 蜂鸣器响 500ms |
| `T` | 立即采集一次 DHT11 |

DHT11 每 2s 自动采集并通过串口打印：

```
Temp: 26 C, Humi: 58 %
```

## 四、集成与编译

本目录只包含应用层源码。HAL 固件库与 FreeRTOS 内核由 CubeMX 生成：

1. CubeMX 新建 F103VET6 工程，HSE 8MHz → 72MHz。
2. USART1：PA9/PA10，115200-8-N-1，开启 NVIC 中断，抢占优先级设为 5
   （须 ≥ `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`）。
3. 中间件选 FreeRTOS 10.x。若自动生成了 `freertos.c` 默认任务，删除或注释其任务创建代码。
4. 将本目录 `Core/Inc` 的 `.h`、`Core/Src` 的 `.c` 复制到工程对应目录。
5. 用本工程的 `FreeRTOSConfig.h` 替换 CubeMX 生成的同名文件。
6. 若 `stm32f1xx_it.c` 中定义了 `SVC_Handler`/`PendSV_Handler`/`SysTick_Handler`，删除这三个函数
   （`FreeRTOSConfig.h` 已映射给内核）。
7. `stm32f1xx_hal_conf.h` 确认启用 `HAL_UART_MODULE_ENABLED`、`HAL_GPIO_MODULE_ENABLED`、`HAL_RCC_MODULE_ENABLED`。
8. 编译下载，串口助手 115200 打开，复位开发板。

## 五、关键实现

- **时间片调度**：主任务用 `xTaskNotifyGive()` 逐个唤醒子任务，子任务用
  `ulTaskNotifyTake(pdTRUE, portMAX_DELAY)` 阻塞等待，实现协作式时间片轮转。
- **DHT11 单总线**：PE6，18ms→30us 起始信号，响应检测后读 5 字节，
  校验 `byte0+byte1+byte2+byte3 == byte4`，成功才打印。微秒延时用 Cortex-M3
  的 DWT 周期计数器，不占用 SysTick。数据读取段进入临界区，防止任务切换破坏时序。
- **HAL 时基**：FreeRTOS 接管 SysTick 后，`vApplicationTickHook()` 调用 `HAL_IncTick()`
  维持 HAL 超时机制。
- **中断安全**：串口接收回调用 `xQueueSendFromISR` + `portYIELD_FROM_ISR`。

## 六、文件清单

```
Core/Inc/
  app_config.h         引脚宏、任务/队列句柄、全局标志
  FreeRTOSConfig.h     内核配置
  main.h               主头文件
  stm32f1xx_it.h       中断声明
  task_led.h / task_beep.h / task_key.h / task_usart.h / task_dht11.h
Core/Src/
  main.c               时钟/GPIO/USART 初始化，启动调度器
  app_config.c         队列创建、主任务(时间片调度)、六个任务创建、钩子函数
  task_led.c           LED 子任务（三色灯）
  task_beep.c          蜂鸣器子任务
  task_key.c           按键子任务
  task_usart.c         串口子任务 + 接收回调
  task_dht11.c         DHT11 驱动与采集子任务
  stm32f1xx_it.c       中断服务程序
README.md
```
