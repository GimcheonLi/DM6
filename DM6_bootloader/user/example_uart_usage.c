/*****************************************************************************
 * @file example_uart_usage.c
 * @brief UART驱动使用示例
 * @version V1.0.0
 * 
 * @copyright (c) 2024, 版权所有
 * 
 * 此文件展示了如何使用UART驱动进行通讯
 *****************************************************************************/

#include "main.h"
#include "uart.h"
#include <stdio.h>
#include <string.h>

/* UART句柄 */
static uart_handle_t uart1_handle;
static uart_handle_t uart2_handle;

/* 调试UART句柄指针（用于printf重定向） */
uart_handle_t* g_uart_debug_handle = NULL;

/**
 * @brief  初始化UART配置
 */
void uart_init_example(void)
{
    uart_config_t uart_config;
    int ret;
    
    /* 初始化UART1 (UART4) - 调试打印口 */
    memset(&uart_config, 0, sizeof(uart_config_t));
    uart_config.channel = UART_CHANNEL_1;
    uart_config.baudrate = 115200;
    uart_config.word_length = USART_WL_8B;
    uart_config.stop_bits = USART_STPB_1;
    uart_config.parity = USART_PE_NO;
    uart_config.enable_tx = true;
    uart_config.enable_rx = true;
    
    ret = uart_init(&uart1_handle, &uart_config);
    if (ret == 0) {
        g_uart_debug_handle = &uart1_handle;  /* 设置为调试打印口 */
        uart_send_string(&uart1_handle, "UART1 initialized!\r\n");
    }
    
    /* 初始化UART2 (UART5) */
    memset(&uart_config, 0, sizeof(uart_config_t));
    uart_config.channel = UART_CHANNEL_2;
    uart_config.baudrate = 115200;
    uart_config.word_length = USART_WL_8B;
    uart_config.stop_bits = USART_STPB_1;
    uart_config.parity = USART_PE_NO;
    uart_config.enable_tx = true;
    uart_config.enable_rx = true;
    
    ret = uart_init(&uart2_handle, &uart_config);
    if (ret == 0) {
        uart_send_string(&uart2_handle, "UART2 initialized!\r\n");
    }
}

/**
 * @brief  阻塞发送示例
 */
void uart_blocking_send_example(void)
{
    const char* message = "Hello from UART1!\r\n";
    
    /* 方式1: 发送字符串 */
    uart_send_string(&uart1_handle, message);
    
    /* 方式2: 发送字节数组 */
    uint8_t data[] = {0x01, 0x02, 0x03, 0x04, 0x05};
    uart_send(&uart1_handle, data, sizeof(data));
    
    /* 方式3: 发送单个字节 */
    uart_send_byte(&uart1_handle, '\n');
    
    /* 方式4: 使用printf */
    uart_printf(&uart1_handle, "Counter: %d\r\n", 123);
}

/**
 * @brief  非阻塞发送示例
 */
void uart_non_blocking_send_example(void)
{
    const char* data = "This is non-blocking send!\r\n";
    
    /* 非阻塞发送到缓冲区 */
    int written = uart_send_nb(&uart1_handle, (uint8_t*)data, strlen(data));
    
    printf("Written: %d bytes\r\n", written);
}

/**
 * @brief  接收数据示例
 */
void uart_receive_example(void)
{
    uint8_t buffer[64];
    int received;
    
    /* 检查接收缓冲区是否有数据 */
    uint16_t available = uart_get_rx_available(&uart1_handle);
    if (available > 0) {
        /* 非阻塞读取所有可用数据 */
        received = uart_receive_nb(&uart1_handle, buffer, sizeof(buffer));
        
        if (received > 0) {
            printf("Received %d bytes: ", received);
            for (int i = 0; i < received; i++) {
                printf("%02X ", buffer[i]);
            }
            printf("\r\n");
        }
    }
}

/**
 * @brief  阻塞接收示例
 */
void uart_blocking_receive_example(void)
{
    uint8_t buffer[64];
    int received;
    
    /* 阻塞接收，等待最多1000ms */
    received = uart_receive(&uart1_handle, buffer, sizeof(buffer), 1000);
    
    if (received > 0) {
        printf("Received %d bytes: %.*s\r\n", received, received, buffer);
    } else {
        printf("Receive timeout!\r\n");
    }
}

/**
 * @brief  串口回环测试
 */
void uart_loopback_test(void)
{
    uint8_t buffer[64];
    int received;
    
    /* 等待接收数据 */
    received = uart_receive(&uart1_handle, buffer, sizeof(buffer), 1000);
    
    if (received > 0) {
        /* 回环发送 */
        uart_send(&uart1_handle, buffer, received);
        uart_send_string(&uart1_handle, "\r\n[Echo]\r\n");
    }
}

/**
 * @brief  双UART数据转发示例
 */
void uart_dual_forward_example(void)
{
    uint8_t buffer[64];
    int received;
    
    /* 从UART1接收 */
    received = uart_receive_nb(&uart1_handle, buffer, sizeof(buffer));
    
    if (received > 0) {
        /* 转发到UART2 */
        uart_send(&uart2_handle, buffer, received);
    }
    
    /* 从UART2接收 */
    received = uart_receive_nb(&uart2_handle, buffer, sizeof(buffer));
    
    if (received > 0) {
        /* 转发到UART1 */
        uart_send(&uart1_handle, buffer, received);
    }
}

/**
 * @brief  清空缓冲区示例
 */
void uart_clear_buffer_example(void)
{
    /* 清空接收缓冲区 */
    uart_clear_rx_buffer(&uart1_handle);
    
    /* 清空发送缓冲区 */
    uart_clear_tx_buffer(&uart1_handle);
    
    printf("Buffers cleared!\r\n");
}

/**
 * @brief  主函数示例
 */
void main_uart_example(void)
{
    /* 系统时钟配置（根据实际情况配置） */
    // SystemInit();
    
    /* 初始化SysTick（需要根据实际情况实现） */
    // SysTick_Config(SystemCoreClock / 1000);
    
    /* 初始化UART */
    uart_init_example();
    
    /* 发送测试消息 */
    uart_send_string(&uart1_handle, "\r\n=== UART Driver Example ===\r\n");
    uart_printf(&uart1_handle, "System initialized! Tick: %lu\r\n", HAL_GetTick());
    
    while (1) {
        /* 示例1: 串口回环测试 */
        uart_loopback_test();
        
        /* 示例2: 双UART数据转发 */
        // uart_dual_forward_example();
        
        /* 延时 */
        // Delay_ms(10);
    }
}

