#ifndef __KEY_H
#define __KEY_H

#define KEY1   GPIO_ReadInputDataBit(GPIOF, GPIO_Pin_1)
#define KEY2   GPIO_ReadInputDataBit(GPIOF, GPIO_Pin_3)
#define KEY3   GPIO_ReadInputDataBit(GPIOF, GPIO_Pin_5)
#define KEY4   GPIO_ReadInputDataBit(GPIOF, GPIO_Pin_7)
#define KEY5   GPIO_ReadInputDataBit(GPIOF, GPIO_Pin_9)

void Key1_Init(void);
void Key2_Init(void);
void Key3_Init(void);
void Key4_Init(void);
void Key5_Init(void);


#endif
