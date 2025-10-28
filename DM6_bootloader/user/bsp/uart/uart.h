/*****************************************************************************
 * @file uart.h
 * @brief UART驱动头文件
 * @version V1.0.0
 * 
 * @copyright (c) 2024, 版权所有
 *****************************************************************************/

#ifndef __UART_H__
#define __UART_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "n32g45x.h"
#include "n32g45x_usart.h"
#include "n32g45x_gpio.h"
#include "n32g45x_rcc.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/*****************************************************************************
 * 宏定义
 *****************************************************************************/

/* UART通道定义 */
#define UART_CH1            (0x01)  /* UART通道1 */
#define UART_CH2            (0x02)  /* UART通道2 */

/* UART配置 */
#define UART_CH1_BAUDRATE   115200  /* 通道1波特率 */
#define UART_CH2_BAUDRATE   115200  /* 通道2波特率 */

/* 接收缓冲区大小 */
#define UART_RX_BUFFER_SIZE 256
#define UART_TX_BUFFER_SIZE 256

/*****************************************************************************
 * 数据结构定义
 *****************************************************************************/

/**
 * @brief UART通道枚举
 */
typedef enum {
    UART_CHANNEL_1 = UART_CH1,  /* UART通道1 (UART4) */
    UART_CHANNEL_2 = UART_CH2   /* UART通道2 (UART5) */
} uart_channel_t;

/**
 * @brief UART配置结构体
 */
typedef struct {
    uart_channel_t channel;      /* UART通道 */
    uint32_t baudrate;           /* 波特率 */
    uint16_t word_length;        /* 数据位长度 */
    uint16_t stop_bits;          /* 停止位 */
    uint16_t parity;             /* 校验位 */
    bool enable_tx;              /* 使能发送 */
    bool enable_rx;              /* 使能接收 */
} uart_config_t;

/**
 * @brief UART句柄结构体
 */
typedef struct {
    USART_Module* usart_base;   /* USART基地址 */
    uart_channel_t channel;      /* UART通道 */
    
    /* 接收相关 */
    uint8_t rx_buffer[UART_RX_BUFFER_SIZE];
    volatile uint16_t rx_write_index;
    volatile uint16_t rx_read_index;
    volatile uint16_t rx_data_cnt;
    
    /* 发送相关 */
    uint8_t tx_buffer[UART_TX_BUFFER_SIZE];
    volatile uint16_t tx_write_index;
    volatile uint16_t tx_read_index;
    volatile uint16_t tx_data_cnt;
    
    /* 状态标志 */
    bool is_busy;
    bool is_initialized;
} uart_handle_t;

/*****************************************************************************
 * 函数声明
 *****************************************************************************/

/**
 * @brief  初始化UART外设
 * @param  handle  UART句柄指针
 * @param  config  UART配置参数指针
 * @return 0-成功, 其他-失败
 */
int uart_init(uart_handle_t* handle, const uart_config_t* config);

/**
 * @brief  UART去初始化
 * @param  handle  UART句柄指针
 */
void uart_deinit(uart_handle_t* handle);

/**
 * @brief  发送单个字节（阻塞）
 * @param  handle  UART句柄指针
 * @param  data    待发送数据
 * @return 0-成功, 其他-失败
 */
int uart_send_byte(uart_handle_t* handle, uint8_t data);

/**
 * @brief  发送数据块（阻塞）
 * @param  handle  UART句柄指针
 * @param  data    待发送数据指针
 * @param  length  数据长度
 * @return 实际发送的数据长度
 */
int uart_send(uart_handle_t* handle, const uint8_t* data, uint16_t length);

/**
 * @brief  发送字符串（阻塞）
 * @param  handle  UART句柄指针
 * @param  str     待发送字符串指针
 * @return 实际发送的字符数
 */
int uart_send_string(uart_handle_t* handle, const char* str);

/**
 * @brief  发送格式化字符串（阻塞）
 * @param  handle  UART句柄指针
 * @param  format  格式化字符串
 * @param  ...     可变参数
 * @return 实际发送的字符数
 */
int uart_printf(uart_handle_t* handle, const char* format, ...);

/**
 * @brief  非阻塞发送（使用FIFO）
 * @param  handle  UART句柄指针
 * @param  data    待发送数据指针
 * @param  length  数据长度
 * @return 成功写入FIFO的字节数
 */
int uart_send_nb(uart_handle_t* handle, const uint8_t* data, uint16_t length);

/**
 * @brief  接收单个字节（阻塞）
 * @param  handle  UART句柄指针
 * @param  timeout 超时时间(ms), 0为永久阻塞
 * @return 接收到的字节, -1表示超时
 */
int uart_receive_byte(uart_handle_t* handle, uint32_t timeout);

/**
 * @brief  接收数据块（阻塞）
 * @param  handle  UART句柄指针
 * @param  buffer  接收缓冲区指针
 * @param  length  期望接收的长度
 * @param  timeout 超时时间(ms)
 * @return 实际接收的数据长度
 */
int uart_receive(uart_handle_t* handle, uint8_t* buffer, uint16_t length, uint32_t timeout);

/**
 * @brief  非阻塞读取可用数据
 * @param  handle  UART句柄指针
 * @param  buffer  接收缓冲区指针
 * @param  length  缓冲区最大长度
 * @return 实际读取的数据长度
 */
int uart_receive_nb(uart_handle_t* handle, uint8_t* buffer, uint16_t length);

/**
 * @brief  获取接收缓冲区可用数据长度
 * @param  handle  UART句柄指针
 * @return 可用数据长度
 */
uint16_t uart_get_rx_available(uart_handle_t* handle);

/**
 * @brief  获取发送缓冲区剩余空间
 * @param  handle  UART句柄指针
 * @return 剩余空间大小
 */
uint16_t uart_get_tx_available(uart_handle_t* handle);

/**
 * @brief  清空接收缓冲区
 * @param  handle  UART句柄指针
 */
void uart_clear_rx_buffer(uart_handle_t* handle);

/**
 * @brief  清空发送缓冲区
 * @param  handle  UART句柄指针
 */
void uart_clear_tx_buffer(uart_handle_t* handle);

/**
 * @brief  检查UART是否忙碌
 * @param  handle  UART句柄指针
 * @return true-忙碌, false-空闲
 */
bool uart_is_busy(uart_handle_t* handle);

/**
 * @brief  UART接收中断处理函数
 * @param  handle  UART句柄指针
 */
void uart_rx_irq_handler(uart_handle_t* handle);

/**
 * @brief  UART发送中断处理函数
 * @param  handle  UART句柄指针
 */
void uart_tx_irq_handler(uart_handle_t* handle);

/**
 * @brief  UART错误中断处理函数
 * @param  handle  UART句柄指针
 */
void uart_error_irq_handler(uart_handle_t* handle);

/**
 * @brief  更新SysTick计数（需要在SysTick_Handler中调用）
 */
void uart_systick_update(void);

/*****************************************************************************
 * 以下为HAL层接口（内部使用，移植时需修改）
 *****************************************************************************/

/**
 * @brief  HAL层 - 配置GPIO引脚
 * @param  channel  UART通道
 */
void uart_hal_gpio_config(uart_channel_t channel);

/**
 * @brief  HAL层 - 配置UART外设
 * @param  handle  UART句柄指针
 * @param  config  UART配置参数指针
 */
void uart_hal_usart_config(uart_handle_t* handle, const uart_config_t* config);

/**
 * @brief  HAL层 - 使能UART接收中断
 * @param  handle  UART句柄指针
 */
void uart_hal_enable_rx_irq(uart_handle_t* handle);

/**
 * @brief  HAL层 - 使能UART发送中断
 * @param  handle  UART句柄指针
 */
void uart_hal_enable_tx_irq(uart_handle_t* handle);

/**
 * @brief  HAL层 - 获取UART句柄
 * @param  channel  UART通道
 * @return UART句柄指针
 */
uart_handle_t* uart_hal_get_handle(uart_channel_t channel);

#ifdef __cplusplus
}
#endif

#endif /* __UART_H__ */

