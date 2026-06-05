#include "exti.h"
#include "led.h"
#include "Key.h"
#include "delay.h"
#include "usart.h"
#include "stm32f4xx_exti.h"
#include "stm32f4xx_syscfg.h"  // F4必须包含，用于SYSCFG时钟和EXTI映射

/*********************************************************************************
 * 文件名: exti.c
 * 功能描述: STM32F407ZBT6外部中断配置驱动（适配原F1逻辑）
 * 说明: 兼容原示波器程序调用，KEY0-4对应GPIOA_Pin0/2/3/4，下降沿触发
 * 适配修改: 1. 替换AFIO为SYSCFG时钟  2. 替换GPIO_EXTILineConfig为SYSCFG_EXTILineConfig
 ********************************************************************************/

/**
 * @brief  外部中断0初始化函数（对应KEY0，GPIOA_Pin0）
 * @note   配置GPIOA_Pin0为下降沿触发的外部中断，F4适配版
 * @param  无
 * @retval 无
 */
void EXTIX0_Init(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;  // 外部中断配置结构体（F4与F1兼容）
    NVIC_InitTypeDef NVIC_InitStructure;  // 中断优先级配置结构体（F4与F1兼容）

    Key1_Init();  // 初始化KEY1对应的GPIO引脚（GPIOA_Pin0，需适配F4版本的key.c）

    // F4关键修改：开启SYSCFG时钟（替代F1的AFIO时钟）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    // F4关键修改：SYSCFG_EXTILineConfig替代GPIO_EXTILineConfig
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource0);
    
    // 配置EXTI_Line0中断参数（与F1逻辑完全一致）
    EXTI_InitStructure.EXTI_Line = EXTI_Line0;                  // 选择EXTI线路0
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;         // 工作在中断模式
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;     // 下降沿触发中断
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;                   // 使能EXTI线路0
    EXTI_Init(&EXTI_InitStructure);                             // 应用EXTI配置参数

    // 配置NVIC中断优先级（EXTI0中断通道，F4与F1兼容）
    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;            // 选择EXTI0中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;   // 抢占优先级1
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;       // 子优先级0
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;             // 使能该中断通道
    NVIC_Init(&NVIC_InitStructure);                             // 应用NVIC配置参数
}

/**
 * @brief  外部中断2初始化函数（对应KEY2，GPIOA_Pin2）
 * @note   配置GPIOA_Pin2为下降沿触发的外部中断，F4适配版
 * @param  无
 * @retval 无
 */
void EXTIX2_Init(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    Key2_Init();  // 初始化KEY2对应的GPIO引脚（GPIOA_Pin2，F4版本）

    // 开启SYSCFG时钟（F4必须）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    // F4 EXTILine映射
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource2);
    
    // EXTI配置（与F1一致）
    EXTI_InitStructure.EXTI_Line = EXTI_Line2;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // NVIC配置（与F1一致）
    NVIC_InitStructure.NVIC_IRQChannel = EXTI2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief  外部中断3初始化函数（对应KEY3，GPIOA_Pin3）
 * @note   配置GPIOA_Pin3为下降沿触发的外部中断，F4适配版
 * @param  无
 * @retval 无
 */
void EXTIX3_Init(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    Key3_Init();  // 初始化KEY3对应的GPIO引脚（GPIOA_Pin3，F4版本）

    // 开启SYSCFG时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    // F4 EXTILine映射
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource3);
    
    // EXTI配置
    EXTI_InitStructure.EXTI_Line = EXTI_Line3;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // NVIC配置
    NVIC_InitStructure.NVIC_IRQChannel = EXTI3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief  外部中断4初始化函数（对应KEY4，GPIOA_Pin4）
 * @note   配置GPIOA_Pin4为下降沿触发的外部中断，F4适配版
 * @param  无
 * @retval 无
 */
void EXTIX4_Init(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    Key4_Init();  // 初始化KEY4对应的GPIO引脚（GPIOA_Pin4，F4版本）

    // 开启SYSCFG时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    // F4 EXTILine映射
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource4);
    
    // EXTI配置
    EXTI_InitStructure.EXTI_Line = EXTI_Line4;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // NVIC配置
    NVIC_InitStructure.NVIC_IRQChannel = EXTI4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}















