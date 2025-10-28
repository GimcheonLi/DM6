/*****************************************************************************
 * @file uart_config.h
 * @brief UART驱动配置文件
 * @version V1.0.0
 * 
 * @copyright (c) 2024, 版权所有
 *****************************************************************************/

#ifndef __UART_CONFIG_H__
#define __UART_CONFIG_H__

/**
 * @brief UART引脚重映射配置
 * 
 * 注意：根据实际硬件配置选择正确的映射
 * 查看 n32g45x_std_periph_driver/inc/n32g45x_gpio.h 中的GPIO重映射定义
 */

/* UART4重映射配置
 * GPIO_RMP1_UART4: PC10(TX), PC11(RX) - 默认配置
 * GPIO_RMP2_UART4: PA0(TX), PA1(RX)  
 * GPIO_RMP3_UART4: PC10(TX), PC11(RX)
 */
#define UART4_GPIO_REMAP     GPIO_RMP1_UART4

/* UART5重映射配置
 * GPIO_RMP1_UART5: PC12(TX), PD2(RX)
 * GPIO_RMP2_UART5: PB14(TX), PB15(RX)
 * GPIO_RMP3_UART5: PB8(TX), PB9(RX)
 */
#define UART5_GPIO_REMAP     GPIO_RMP1_UART5

#endif /* __UART_CONFIG_H__ */

