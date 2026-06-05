#ifndef __LED_H
#define __LED_H

#include "stm32f4xx.h"

/************************** 适配主函数的宏定义 **************************/
#define LED0    GPIO_Pin_1  // 主函数中用到的LED0对应GPIOB_Pin_11

/************************** 函数声明（解决主函数隐式声明警告） **************************/
void LED_Init(void);         // LED初始化
void LED_ON(void);           // LED开启
void LED_OFF(void);          // LED关闭
void LED_Toggle(uint16_t led_pin); // LED状态翻转（主函数核心调用）

#endif







