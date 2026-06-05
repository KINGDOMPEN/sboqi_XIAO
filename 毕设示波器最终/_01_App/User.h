/* ****************************
 * Project description:
 *
 * A Project empty template head file
 *
 * Author: 创新基地 -> 2023 Bo
 *
 * Creation Date: 2023/04/07
 *
 * Update date: 2023/04/07
 * ****************************/
#ifndef USER_H
#define USER_H

/* ***************************** Include & Define Part     	*****************************
 * 头文件声明及宏定义区
 * */
#include "User_header.h"

#define TitleLength 5
#define TitleStr "基于STM32的示波器设计"
#define ModelVerStr "Date:1-2026/06/09"
#define UserVerStr "User:lht"

#define MenuChoiceNum 4
#define Menu1Choice1 "模板选项1"
#define Menu1Choice2 "模板选项2"
#define Menu1Choice3 "模板选项3"
#define Menu1Choice4 "模板选项4"
#define Menu1Choice5 "模板选项5"


// ADC数据长度
#define ADCDataLength 256

extern uint8_t FLAG;
extern float Vol1[];
extern uint16_t INDEX;
/* ***************************** Function Declaration Part  *****************************
 * 函数声明??
 * */
void User_main(void);

void Init_All(void);

void Disp_Main(void);
void Disp_Main1(void);
void Show_Val( uint8_t location , float value , char *str );
void Change_Menu( uint8_t menu_sign );

void MenuHaddler_1(void);
void MenuHaddler_2(void);
void MenuHaddler_3(void);
void MenuHaddler_4(void);
void MenuHaddler_5(void);

uint16_t Get_FreSpectrum( float vol_data[ADCDataLength] );
float ADS1256_ReadVol( uint8_t ch_1 , uint8_t ch_2 , uint8_t mode );
float PS2_ReadNum( float num );

/* ***************************** Variable definition Part   *****************************/

extern uint8_t show_open;
extern uint8_t stop;
extern uint16_t buchang;



#endif






