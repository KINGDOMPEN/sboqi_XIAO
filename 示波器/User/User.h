#ifndef USER_H
#define USER_H

/******************************  系统头文件包含  *************************/
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include <math.h>

/******************************  STM32及外设驱动头文件  *************************/
#include "stm32f4xx.h"                  // Device header
#include "Delay.h"                      // 延时驱动头文件
#include "usart.h"                      // USART1驱动头文件
//#include "usart3.h"                     // USART3驱动头文件
#include "TFT_LCD.h"                       // OLED驱动头文件
#include "exti.h"                       // 外部中断驱动头文件
#include "Key.h"                        // 按键驱动头文件
#include "adc.h"                        // ADC驱动头文件
#include "Timer.h"                      // 定时器驱动头文件
#include "FFT.h"                        // FFT算法头文件
#include "Encoder.h"                    // 编码器驱动头文件

/******************************  函数声明  *************************/

/**
 * @brief  初始化所有外设
 * @param  无
 * @retval 无
 */
void Init_ALL(void);

/**
 * @brief  OLED显示波形
 * @param  无
 * @retval 无
 */
void OLED_Show_Wave(void);

/**
 * @brief  OLED显示数据（采样频率相关）
 * @param  fre_sam: 输入的采样频率值（浮点型）
 * @retval 无
 */
void OLED_Show_Data(float fre_sam);  // 原Date为笔误，修正为Data

/**
 * @brief  OLED显示频谱图
 * @param  fre_sam: 输入的采样频率值（浮点型）
 * @retval 无
 */
void OLED_Show_SPEC(float fre_sam);

/**
 * @brief  自定义多串口打印函数
 * @param  i: 串口编号（如1对应USART1，3对应USART3）
 * @param  format: 格式化输出字符串
 * @param  ...: 可变参数（与printf用法一致）
 * @retval 无
 */
void Printf(int i, char *format, ...);

/**
 * @brief  获取采样频率/实际频率值
 * @param  无
 * @retval 返回获取到的频率值（浮点型）
 */
float Obtain_Fre(void);

/**
 * @brief  校准并获取准确的频率值
 * @param  无
 * @retval 无
 */
void Right_Fre(void);

/**
 * @brief  判断当前波形类型
 * @param  无
 * @retval 返回波形类型标识（uint8_t型，不同值对应不同波形）
 */
uint8_t Judge_Wave(void);

#endif /* USER_H */
