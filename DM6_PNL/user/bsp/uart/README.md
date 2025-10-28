# UART驱动说明文档

## 概述
这是一个为N32G452RCL6设计的UART驱动程序，具有移植性强、框架清晰、层次分明的特点。

## 硬件配置
- **UART4（通道1）**: PC10(TX), PC11(RX) - 调试打印口
- **UART5（通道2）**: PC12(TX), PD2(RX) - 通用串口

## 驱动架构

### 层次结构
```
┌─────────────────────────────────────────┐
│          应用层 (Application)           │
│         - uart_send()                   │
│         - uart_receive()                │
│         - uart_printf()                 │
└─────────────────┬───────────────────────┘
                  │
┌─────────────────▼───────────────────────┐
│          驱动层 (Driver Layer)           │
│         - FIFO管理                       │
│         - 阻塞/非阻塞接口                │
│         - 中断处理                       │
└─────────────────┬───────────────────────┘
                  │
┌─────────────────▼───────────────────────┐
│          HAL层 (Hardware Abstract)       │
│         - GPIO配置                        │
│         - UART外设初始化                  │
│         - 中断配置                        │
└─────────────────┬───────────────────────┘
                  │
┌─────────────────▼───────────────────────┐
│         配置层 (Configuration Layer)     │
│         - 引脚定义                        │
│         - 时钟配置                        │
│         - 重映射配置                      │
└─────────────────────────────────────────┘
```

## 主要特性

### 1. 双通道支持
- UART4: PC10(TX)/PC11(RX)
- UART5: PC12(TX)/PD2(RX)

### 2. 多种发送模式
- **阻塞发送**: `uart_send()` - 等待发送完成
- **非阻塞发送**: `uart_send_nb()` - 使用FIFO缓冲区
- **字符串发送**: `uart_send_string()`
- **格式化打印**: `uart_printf()`

### 3. 多种接收模式
- **阻塞接收**: `uart_receive()` - 带超时
- **非阻塞接收**: `uart_receive_nb()` - 即时返回
- **获取可用数据**: `uart_get_rx_available()`

### 4. FIFO缓冲区
- 接收FIFO: 256字节
- 发送FIFO: 256字节
- 支持环形缓冲区

### 5. 中断驱动
- 接收中断自动处理
- 发送中断自动处理
- 错误中断处理

## 快速开始

### 1. 初始化UART

```c
#include "uart.h"

uart_handle_t uart1_handle;
uart_config_t config;

/* 配置UART参数 */
config.channel = UART_CHANNEL_1;      /* 选择通道1 (UART4) */
config.baudrate = 115200;              /* 波特率 */
config.word_length = USART_WL_8B;      /* 8位数据位 */
config.stop_bits = USART_STPB_1;       /* 1位停止位 */
config.parity = USART_PE_NO;           /* 无校验 */
config.enable_tx = true;               /* 使能发送 */
config.enable_rx = true;                /* 使能接收 */

/* 初始化 */
uart_init(&uart1_handle, &config);
```

### 2. 发送数据

```c
/* 方式1: 发送字符串 */
uart_send_string(&uart1_handle, "Hello World!\r\n");

/* 方式2: 发送字节数组 */
uint8_t data[] = {0x01, 0x02, 0x03};
uart_send(&uart1_handle, data, sizeof(data));

/* 方式3: 格式化输出 */
uart_printf(&uart1_handle, "Value: %d\r\n", 123);

/* 方式4: 非阻塞发送 */
uart_send_nb(&uart1_handle, data, sizeof(data));
```

### 3. 接收数据

```c
/* 方式1: 阻塞接收（带超时） */
uint8_t buffer[64];
int received = uart_receive(&uart1_handle, buffer, sizeof(buffer), 1000);
if (received > 0) {
    // 处理接收到的数据
}

/* 方式2: 非阻塞接收 */
int received = uart_receive_nb(&uart1_handle, buffer, sizeof(buffer));

/* 方式3: 检查可用数据 */
uint16_t available = uart_get_rx_available(&uart1_handle);
if (available > 0) {
    uart_receive_nb(&uart1_handle, buffer, sizeof(buffer));
}
```

## 移植指南

### 修改引脚配置

在 `uart.c` 中的 `uart_hw_configs[]` 数组修改引脚定义：

```c
static const uart_hw_config_t uart_hw_configs[] = {
    /* 修改这里配置TX/RX引脚 */
    {
        .gpio_port_tx = (GPIO_Module*)GPIOC,
        .gpio_port_rx = (GPIO_Module*)GPIOC,
        .tx_pin = GPIO_PIN_10,
        .rx_pin = GPIO_PIN_11,
        ...
    }
};
```

### 添加更多UART通道

1. 在 `uart.h` 中扩展通道定义
2. 在 `uart.c` 的 `uart_hw_configs[]` 中添加配置
3. 增加中断处理函数

### 修改缓冲区大小

在 `uart.h` 中修改：

```c
#define UART_RX_BUFFER_SIZE 512  /* 修改接收缓冲区大小 */
#define UART_TX_BUFFER_SIZE 512  /* 修改发送缓冲区大小 */
```

## 中断配置

### 1. 在中断文件中注册

在 `n32g45x_it.c` 中，中断处理函数已经实现：

```c
void UART4_IRQHandler(void)  /* UART4中断 */
void UART5_IRQHandler(void)  /* UART5中断 */
```

### 2. 配置中断优先级（可选）

```c
#include "misc.h"

NVIC_InitType NVIC_InitStructure;
NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
NVIC_InitStructure.NVIC_IRQChannelPriority = 2;
NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
NVIC_Init(&NVIC_InitStructure);
```

### 3. 更新SysTick（需要实现）

在SysTick_Handler中调用：

```c
void SysTick_Handler(void)
{
    uart_systick_update();  /* 更新UART的时间计数 */
    // 其他处理
}
```

## API参考

### 初始化函数
- `uart_init()` - 初始化UART
- `uart_deinit()` - 去初始化UART

### 发送函数
- `uart_send_byte()` - 发送单字节（阻塞）
- `uart_send()` - 发送数据块（阻塞）
- `uart_send_string()` - 发送字符串
- `uart_printf()` - 格式化打印
- `uart_send_nb()` - 非阻塞发送

### 接收函数
- `uart_receive_byte()` - 接收单字节（阻塞）
- `uart_receive()` - 接收数据块（阻塞）
- `uart_receive_nb()` - 非阻塞接收
- `uart_get_rx_available()` - 获取可用数据量

### 工具函数
- `uart_clear_rx_buffer()` - 清空接收缓冲区
- `uart_clear_tx_buffer()` - 清空发送缓冲区
- `uart_is_busy()` - 检查是否忙碌
- `uart_get_tx_available()` - 获取发送缓冲区剩余空间

## 注意事项

1. **引脚重映射**: 根据实际硬件，可能需要调整GPIO重映射配置
2. **时钟配置**: 确保系统时钟已正确配置
3. **中断优先级**: 合理配置UART中断优先级
4. **阻塞时间**: 阻塞函数会占用CPU时间，注意使用场景
5. **缓冲区溢出**: 注意FIFO缓冲区大小，避免数据丢失

## 移植性说明

### 易移植的部分
- 硬件配置层（引脚定义）
- 缓冲区大小
- 波特率配置
- 中断处理

### 需要修改的部分
- GPIO初始化函数（根据不同的HAL库）
- 时钟使能函数
- 中断处理函数名（不同MCU可能不同）

## 示例代码

详细示例请参考 `example_uart_usage.c`

## 版本历史

- **V1.0.0** (2024)
  - 初始版本
  - 支持UART4/UART5双通道
  - 支持阻塞/非阻塞模式
  - 支持FIFO缓冲区

## 许可证

版权所有

