/*****************************************************************************
 * @file uart.c
 * @brief UART驱动实现文件
 * @version V1.0.0
 * 
 * @copyright (c) 2024, 版权所有
 *****************************************************************************/

#include "uart.h"
#include "string.h"
#include <stdarg.h>
#include <stdio.h>

/* 简化的SysTick延时（如果SystemCoreClock未定义，使用默认值） */
#ifndef SystemCoreClock
#define SystemCoreClock 72000000
#endif

/* HAL_GetTick的实现（需要根据实际情况修改） */
static volatile uint32_t systick_counter = 0;

/**
 * @brief  获取系统滴答计数
 * @return 系统滴答计数
 */
uint32_t HAL_GetTick(void)
{
    return systick_counter;
}

/**
 * @brief  SysTick处理函数（需要在SysTick_Handler中调用）
 */
void uart_systick_update(void)
{
    systick_counter++;
}

/*****************************************************************************
 * 配置层 - 引脚定义和硬件配置
 *****************************************************************************/

/* UART通道对应的外设和引脚定义 */
typedef struct {
    USART_Module* usart_base;        /* UART外设基地址 */
    
    /* GPIO配置 */
    GPIO_Module* gpio_port_tx;      /* TX GPIO端口 */
    GPIO_Module* gpio_port_rx;      /* RX GPIO端口 */
    uint16_t tx_pin;                 /* TX引脚 */
    uint16_t rx_pin;                 /* RX引脚 */
    
    /* 时钟配置 */
    uint32_t gpio_clk_tx;            /* TX GPIO时钟 */
    uint32_t gpio_clk_rx;            /* RX GPIO时钟 */
    uint32_t usart_clk;              /* UART时钟 */
    uint32_t usart_reset;             /* UART复位位 */
    
    /* 中断配置 */
    uint32_t rx_irqn;                 /* 接收中断号 */
    uint32_t tx_irqn;                 /* 发送中断号 */
} uart_hw_config_t;

/* UART硬件配置表 */
static const uart_hw_config_t uart_hw_configs[] = {
    /* UART Channel 1 (UART4) - PC10(TX), PC11(RX) */
    {
        .usart_base = (USART_Module*)UART4,
        .gpio_port_tx = (GPIO_Module*)GPIOC,
        .gpio_port_rx = (GPIO_Module*)GPIOC,
        .tx_pin = GPIO_PIN_10,
        .rx_pin = GPIO_PIN_11,
        .gpio_clk_tx = RCC_APB2_PERIPH_GPIOC,
        .gpio_clk_rx = RCC_APB2_PERIPH_GPIOC,
        .usart_clk = RCC_APB1_PERIPH_UART4,
        .usart_reset = RCC_APB1_PERIPH_UART4,
        .rx_irqn = UART4_IRQn,
        .tx_irqn = UART4_IRQn,
    },
    
    /* UART Channel 2 (UART5) - PC12(TX), PD2(RX) */
    {
        .usart_base = (USART_Module*)UART5,
        .gpio_port_tx = (GPIO_Module*)GPIOC,
        .gpio_port_rx = (GPIO_Module*)GPIOD,
        .tx_pin = GPIO_PIN_12,
        .rx_pin = GPIO_PIN_2,
        .gpio_clk_tx = RCC_APB2_PERIPH_GPIOC,
        .gpio_clk_rx = RCC_APB2_PERIPH_GPIOD,
        .usart_clk = RCC_APB1_PERIPH_UART5,
        .usart_reset = RCC_APB1_PERIPH_UART5,
        .rx_irqn = UART5_IRQn,
        .tx_irqn = UART5_IRQn,
    }
};

/* UART句柄表 */
static uart_handle_t uart_handles[2] = {0};

/*****************************************************************************
 * 私有函数声明
 *****************************************************************************/

static bool uart_check_channel(uart_channel_t channel);
static void uart_delay_us(uint32_t us);

/*****************************************************************************
 * HAL层实现
 *****************************************************************************/

/**
 * @brief  获取UART句柄
 */
uart_handle_t* uart_hal_get_handle(uart_channel_t channel)
{
    if (!uart_check_channel(channel)) {
        return NULL;
    }
    
    uint8_t index = (channel == UART_CHANNEL_1) ? 0 : 1;
    return &uart_handles[index];
}

/**
 * @brief  配置GPIO引脚
 */
void uart_hal_gpio_config(uart_channel_t channel)
{
    if (!uart_check_channel(channel)) {
        return;
    }
    
    uint8_t index = (channel == UART_CHANNEL_1) ? 0 : 1;
    const uart_hw_config_t* config = &uart_hw_configs[index];
    GPIO_InitType GPIO_InitStructure;
    
    /* 使能GPIO和UART时钟 */
    RCC_EnableAPB2PeriphClk(config->gpio_clk_tx | config->gpio_clk_rx | RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(config->usart_clk, ENABLE);
    
    /* UART4引脚重映射配置 */
    if (channel == UART_CHANNEL_1) {
        /* PC10/PC11重映射为UART4 */
        GPIO_ConfigPinRemap(GPIO_RMP1_UART4, DISABLE); /* 清除之前的配置 */
        GPIO_ConfigPinRemap(GPIO_RMP1_UART4, ENABLE);  /* 使能PC10/PC11作为UART4 */
    }
    /* UART5引脚重映射配置 */
    else if (channel == UART_CHANNEL_2) {
        /* PC12/PD2重映射为UART5 */
        GPIO_ConfigPinRemap(GPIO_RMP1_UART5, DISABLE); /* 清除之前的配置 */
        GPIO_ConfigPinRemap(GPIO_RMP1_UART5, ENABLE);  /* 使能PC12/PD2作为UART5 */
    }
    
    /* 配置TX引脚为复用推挽输出 */
    GPIO_InitStructure.Pin = config->tx_pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitPeripheral(config->gpio_port_tx, &GPIO_InitStructure);
    
    /* 配置RX引脚为复用功能 */
    GPIO_InitStructure.Pin = config->rx_pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitPeripheral(config->gpio_port_rx, &GPIO_InitStructure);
}

/**
 * @brief  配置UART外设
 */
void uart_hal_usart_config(uart_handle_t* handle, const uart_config_t* config)
{
    if (!handle || !config) {
        return;
    }
    
    USART_InitType USART_InitStructure;
    
    /* 默认配置 */
    USART_StructInit(&USART_InitStructure);
    
    /* 配置波特率 */
    USART_InitStructure.BaudRate = config->baudrate;
    
    /* 配置数据位 */
    USART_InitStructure.WordLength = config->word_length;
    
    /* 配置停止位 */
    USART_InitStructure.StopBits = config->stop_bits;
    
    /* 配置校验位 */
    USART_InitStructure.Parity = config->parity;
    
    /* 配置模式 */
    if (config->enable_tx && config->enable_rx) {
        USART_InitStructure.Mode = USART_MODE_TX | USART_MODE_RX;
    } else if (config->enable_tx) {
        USART_InitStructure.Mode = USART_MODE_TX;
    } else if (config->enable_rx) {
        USART_InitStructure.Mode = USART_MODE_RX;
    }
    
    /* 硬件流控制 */
    USART_InitStructure.HardwareFlowControl = USART_HFCTRL_NONE;
    
    /* 初始化UART */
    USART_Init(handle->usart_base, &USART_InitStructure);
    
    /* 使能UART */
    USART_Enable(handle->usart_base, ENABLE);
    
    /* 清空标志位 */
    USART_ClrFlag(handle->usart_base, USART_FLAG_TXC);
    USART_ClrFlag(handle->usart_base, USART_FLAG_RXDNE);
}

/**
 * @brief  使能接收中断
 */
void uart_hal_enable_rx_irq(uart_handle_t* handle)
{
    if (!handle) {
        return;
    }
    
    /* 配置接收中断 */
    USART_ConfigInt(handle->usart_base, USART_INT_RXDNE, ENABLE);
}

/**
 * @brief  使能发送中断
 */
void uart_hal_enable_tx_irq(uart_handle_t* handle)
{
    if (!handle) {
        return;
    }
    
    /* 注意：UART发送中断需要在使用时动态配置 */
}

/*****************************************************************************
 * 驱动层实现
 *****************************************************************************/

/**
 * @brief  检查通道有效性
 */
static bool uart_check_channel(uart_channel_t channel)
{
    return (channel == UART_CHANNEL_1 || channel == UART_CHANNEL_2);
}

/**
 * @brief  微秒延时
 */
static void uart_delay_us(uint32_t us)
{
    uint32_t delay = us * (SystemCoreClock / 1000000U) / 4;
    while (delay--);
}

/**
 * @brief  重定向printf到UART（可选功能）
 */
int fputc(int ch, FILE* f)
{
    extern uart_handle_t* g_uart_debug_handle;
    
    if (g_uart_debug_handle && g_uart_debug_handle->is_initialized) {
        uart_send_byte(g_uart_debug_handle, (uint8_t)ch);
    }
    return ch;
}

/**
 * @brief  初始化UART
 */
int uart_init(uart_handle_t* handle, const uart_config_t* config)
{
    if (!handle || !config) {
        return -1;
    }
    
    if (!uart_check_channel(config->channel)) {
        return -2;
    }
    
    if (handle->is_initialized) {
        return -3;  /* 已经初始化 */
    }
    
    /* 初始化句柄 */
    memset(handle, 0, sizeof(uart_handle_t));
    
    /* 设置基本信息 */
    uint8_t index = (config->channel == UART_CHANNEL_1) ? 0 : 1;
    handle->usart_base = (USART_Module*)uart_hw_configs[index].usart_base;
    handle->channel = config->channel;
    
    /* 配置GPIO */
    uart_hal_gpio_config(config->channel);
    
    /* 配置UART */
    uart_hal_usart_config(handle, config);
    
    /* 使能接收中断 */
    if (config->enable_rx) {
        uart_hal_enable_rx_irq(handle);
    }
    
    /* 标记为已初始化 */
    handle->is_initialized = true;
    
    return 0;
}

/**
 * @brief  去初始化UART
 */
void uart_deinit(uart_handle_t* handle)
{
    if (!handle) {
        return;
    }
    
    if (!handle->is_initialized) {
        return;
    }
    
    /* 禁用UART */
    USART_Enable(handle->usart_base, DISABLE);
    
    /* 禁用中断 */
    USART_ConfigInt(handle->usart_base, USART_INT_RXDNE, DISABLE);
    USART_ConfigInt(handle->usart_base, USART_INT_TXDE, DISABLE);
    
    /* 复位UART */
    if (handle->channel == UART_CHANNEL_1) {
        RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_UART4, ENABLE);
        RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_UART4, DISABLE);
    } else {
        RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_UART5, ENABLE);
        RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_UART5, DISABLE);
    }
    
    /* 清空缓冲区 */
    uart_clear_rx_buffer(handle);
    uart_clear_tx_buffer(handle);
    
    /* 标记为未初始化 */
    handle->is_initialized = false;
}

/**
 * @brief  发送单个字节（阻塞）
 */
int uart_send_byte(uart_handle_t* handle, uint8_t data)
{
    if (!handle || !handle->is_initialized) {
        return -1;
    }
    
    /* 等待发送缓冲区空 */
    while (USART_GetFlagStatus(handle->usart_base, USART_FLAG_TXDE) == RESET);
    
    /* 发送数据 */
    USART_SendData(handle->usart_base, data);
    
    /* 等待发送完成 */
    while (USART_GetFlagStatus(handle->usart_base, USART_FLAG_TXC) == RESET);
    USART_ClrFlag(handle->usart_base, USART_FLAG_TXC);
    
    return 0;
}

/**
 * @brief  发送数据块（阻塞）
 */
int uart_send(uart_handle_t* handle, const uint8_t* data, uint16_t length)
{
    if (!handle || !data || !handle->is_initialized) {
        return -1;
    }
    
    for (uint16_t i = 0; i < length; i++) {
        if (uart_send_byte(handle, data[i]) != 0) {
            return i;
        }
    }
    
    return length;
}

/**
 * @brief  发送字符串（阻塞）
 */
int uart_send_string(uart_handle_t* handle, const char* str)
{
    if (!str) {
        return -1;
    }
    
    return uart_send(handle, (const uint8_t*)str, strlen(str));
}

/**
 * @brief  发送格式化字符串
 */
int uart_printf(uart_handle_t* handle, const char* format, ...)
{
    if (!handle || !format) {
        return -1;
    }
    
    char buffer[256] = {0};
    va_list args;
    va_start(args, format);
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    if (len > 0) {
        return uart_send(handle, (uint8_t*)buffer, len);
    }
    
    return -1;
}

/**
 * @brief  非阻塞发送（使用FIFO）
 */
int uart_send_nb(uart_handle_t* handle, const uint8_t* data, uint16_t length)
{
    if (!handle || !data || !handle->is_initialized) {
        return -1;
    }
    
    uint16_t written = 0;
    
    for (uint16_t i = 0; i < length; i++) {
        /* 检查FIFO是否满 */
        if (handle->tx_data_cnt >= UART_TX_BUFFER_SIZE) {
            break;
        }
        
        /* 写入FIFO */
        handle->tx_buffer[handle->tx_write_index] = data[i];
        handle->tx_write_index = (handle->tx_write_index + 1) % UART_TX_BUFFER_SIZE;
        
        __disable_irq();
        handle->tx_data_cnt++;
        __enable_irq();
        
        written++;
    }
    
    /* 使能发送中断 */
    if (handle->tx_data_cnt > 0 && !handle->is_busy) {
        handle->is_busy = true;
        USART_ConfigInt(handle->usart_base, USART_INT_TXDE, ENABLE);
    }
    
    return written;
}

/**
 * @brief  接收单个字节（阻塞）
 */
int uart_receive_byte(uart_handle_t* handle, uint32_t timeout)
{
    if (!handle || !handle->is_initialized) {
        return -1;
    }
    
    uint32_t start_time = 0;
    
    /* 等待数据 */
    while (handle->rx_data_cnt == 0) {
        if (timeout != 0) {
            if (start_time == 0) {
                start_time = HAL_GetTick();
            }
            
            if ((HAL_GetTick() - start_time) > timeout) {
                return -1;  /* 超时 */
            }
        }
    }
    
    /* 读取数据 */
    __disable_irq();
    uint8_t data = handle->rx_buffer[handle->rx_read_index];
    handle->rx_read_index = (handle->rx_read_index + 1) % UART_RX_BUFFER_SIZE;
    handle->rx_data_cnt--;
    __enable_irq();
    
    return data;
}

/**
 * @brief  接收数据块（阻塞）
 */
int uart_receive(uart_handle_t* handle, uint8_t* buffer, uint16_t length, uint32_t timeout)
{
    if (!handle || !buffer || !handle->is_initialized) {
        return -1;
    }
    
    uint16_t received = 0;
    uint32_t start_time = HAL_GetTick();
    
    while (received < length) {
        if (handle->rx_data_cnt > 0) {
            buffer[received] = (uint8_t)uart_receive_byte(handle, 0);
            received++;
        } else {
            if (timeout != 0) {
                if ((HAL_GetTick() - start_time) > timeout) {
                    break;
                }
            }
        }
    }
    
    return received;
}

/**
 * @brief  非阻塞读取
 */
int uart_receive_nb(uart_handle_t* handle, uint8_t* buffer, uint16_t length)
{
    if (!handle || !buffer || !handle->is_initialized) {
        return -1;
    }
    
    uint16_t read = 0;
    
    while (read < length && handle->rx_data_cnt > 0) {
        buffer[read] = handle->rx_buffer[handle->rx_read_index];
        
        __disable_irq();
        handle->rx_read_index = (handle->rx_read_index + 1) % UART_RX_BUFFER_SIZE;
        handle->rx_data_cnt--;
        __enable_irq();
        
        read++;
    }
    
    return read;
}

/**
 * @brief  获取接收缓冲区可用数据
 */
uint16_t uart_get_rx_available(uart_handle_t* handle)
{
    if (!handle) {
        return 0;
    }
    
    return handle->rx_data_cnt;
}

/**
 * @brief  获取发送缓冲区剩余空间
 */
uint16_t uart_get_tx_available(uart_handle_t* handle)
{
    if (!handle) {
        return 0;
    }
    
    return (UART_TX_BUFFER_SIZE - handle->tx_data_cnt);
}

/**
 * @brief  清空接收缓冲区
 */
void uart_clear_rx_buffer(uart_handle_t* handle)
{
    if (!handle) {
        return;
    }
    
    __disable_irq();
    handle->rx_read_index = 0;
    handle->rx_write_index = 0;
    handle->rx_data_cnt = 0;
    __enable_irq();
}

/**
 * @brief  清空发送缓冲区
 */
void uart_clear_tx_buffer(uart_handle_t* handle)
{
    if (!handle) {
        return;
    }
    
    __disable_irq();
    handle->tx_read_index = 0;
    handle->tx_write_index = 0;
    handle->tx_data_cnt = 0;
    handle->is_busy = false;
    __enable_irq();
}

/**
 * @brief  检查UART是否忙碌
 */
bool uart_is_busy(uart_handle_t* handle)
{
    if (!handle) {
        return false;
    }
    
    return handle->is_busy;
}

/*****************************************************************************
 * 中断处理函数
 *****************************************************************************/

/**
 * @brief  接收中断处理
 */
void uart_rx_irq_handler(uart_handle_t* handle)
{
    if (!handle) {
        return;
    }
    
    /* 检查是否接收中断 */
    if (USART_GetIntStatus(handle->usart_base, USART_INT_RXDNE) != RESET) {
        /* 检查FIFO是否满 */
        if (handle->rx_data_cnt < UART_RX_BUFFER_SIZE) {
            /* 读取数据 */
            uint8_t data = USART_ReceiveData(handle->usart_base);
            
            /* 写入FIFO */
            handle->rx_buffer[handle->rx_write_index] = data;
            handle->rx_write_index = (handle->rx_write_index + 1) % UART_RX_BUFFER_SIZE;
            handle->rx_data_cnt++;
        }
        
        /* 清除中断标志 */
        USART_ClrIntPendingBit(handle->usart_base, USART_INT_RXDNE);
    }
}

/**
 * @brief  发送中断处理
 */
void uart_tx_irq_handler(uart_handle_t* handle)
{
    if (!handle) {
        return;
    }
    
    /* 检查是否发送中断 */
    if (USART_GetIntStatus(handle->usart_base, USART_INT_TXDE) != RESET) {
        if (handle->tx_data_cnt > 0) {
            /* 发送数据 */
            uint8_t data = handle->tx_buffer[handle->tx_read_index];
            USART_SendData(handle->usart_base, data);
            
            handle->tx_read_index = (handle->tx_read_index + 1) % UART_TX_BUFFER_SIZE;
            handle->tx_data_cnt--;
            
            /* 清除中断标志 */
            USART_ClrIntPendingBit(handle->usart_base, USART_INT_TXDE);
        } else {
            /* FIFO空，禁用发送中断 */
            handle->is_busy = false;
            USART_ConfigInt(handle->usart_base, USART_INT_TXDE, DISABLE);
        }
    }
}

/**
 * @brief  错误中断处理
 */
void uart_error_irq_handler(uart_handle_t* handle)
{
    if (!handle) {
        return;
    }
    
    /* 检查溢出错误 */
    if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_OREF) != RESET) {
        USART_ClrFlag(handle->usart_base, USART_FLAG_OREF);
    }
    
    /* 检查噪声错误 */
    if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_NEF) != RESET) {
        USART_ClrFlag(handle->usart_base, USART_FLAG_NEF);
    }
    
    /* 检查帧错误 */
    if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_FEF) != RESET) {
        USART_ClrFlag(handle->usart_base, USART_FLAG_FEF);
    }
}

/*****************************************************************************
 * 外部中断处理函数（需要在中断文件中注册）
 *****************************************************************************/

/**
 * @brief  UART4中断处理函数
 */
void UART4_IRQHandler(void)
{
    uart_handle_t* handle = uart_hal_get_handle(UART_CHANNEL_1);
    
    if (handle && handle->is_initialized) {
        /* 接收中断 */
        if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_RXDNE) != RESET) {
            uart_rx_irq_handler(handle);
        }
        
        /* 发送中断 */
        if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_TXDE) != RESET) {
            uart_tx_irq_handler(handle);
        }
        
        /* 错误中断 */
        if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_OREF) != RESET ||
            USART_GetFlagStatus(handle->usart_base, USART_FLAG_NEF) != RESET ||
            USART_GetFlagStatus(handle->usart_base, USART_FLAG_FEF) != RESET) {
            uart_error_irq_handler(handle);
        }
    }
}

/**
 * @brief  UART5中断处理函数
 */
void UART5_IRQHandler(void)
{
    uart_handle_t* handle = uart_hal_get_handle(UART_CHANNEL_2);
    
    if (handle && handle->is_initialized) {
        /* 接收中断 */
        if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_RXDNE) != RESET) {
            uart_rx_irq_handler(handle);
        }
        
        /* 发送中断 */
        if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_TXDE) != RESET) {
            uart_tx_irq_handler(handle);
        }
        
        /* 错误中断 */
        if (USART_GetFlagStatus(handle->usart_base, USART_FLAG_OREF) != RESET ||
            USART_GetFlagStatus(handle->usart_base, USART_FLAG_NEF) != RESET ||
            USART_GetFlagStatus(handle->usart_base, USART_FLAG_FEF) != RESET) {
            uart_error_irq_handler(handle);
        }
    }
}

