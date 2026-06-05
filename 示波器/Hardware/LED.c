#include "stm32f4xx.h"                  // Device header
#include "led.h"                        // 包含头文件，确保宏和函数声明一致

/**
 * @brief  LED初始化函数（GPIOB_Pin_11 推挽输出，上拉，50MHz）
 * @note   适配主函数的LED0（对应GPIOB_Pin_11）
 * @param  无
 * @retval 无
 */
void LED_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE); // 开启GPIOB时钟
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;        // 输出模式
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;       // 推挽输出
	GPIO_InitStructure.GPIO_Pin = LED0;                  // 使用LED0宏（GPIOB_Pin_11）
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;         // 上拉
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;    // 50MHz速率
	GPIO_Init(GPIOB, &GPIO_InitStructure);               // 初始化GPIOB
	
	LED_OFF(); // 默认关闭LED
}

/**
 * @brief  LED开启函数（GPIOB_Pin_11置低）
 * @param  无
 * @retval 无
 */
void LED_ON(void)
{
	GPIO_ResetBits(GPIOB, LED0); // LED0对应引脚置低（点亮，根据硬件电路调整）
}

/**
 * @brief  LED关闭函数（GPIOB_Pin_11置高）
 * @param  无
 * @retval 无
 */
void LED_OFF(void)
{
	GPIO_SetBits(GPIOB, LED0); // LED0对应引脚置高（熄灭，根据硬件电路调整）
}

/**
 * @brief  LED状态翻转函数（主函数核心调用）
 * @param  led_pin: 要翻转的LED引脚（如LED0）
 * @retval 无
 */
void LED_Toggle(uint16_t led_pin)
{
	// 读取当前引脚电平，反转后写入
	if(GPIO_ReadOutputDataBit(GPIOA, led_pin) == Bit_RESET)
	{
		GPIO_SetBits(GPIOB, led_pin);
	}
	else
	{
		GPIO_ResetBits(GPIOB, led_pin);
	}
}



