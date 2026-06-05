/**
  ******************************************************************************
  * @file           : ADC.h
  * @brief          : STM32F407 ADC1����ͷ�ļ�
  * @note           : ������������õĺ�����ȫ�ֱ������궨��������ò���
  ******************************************************************************
  */
#ifndef __ADC_H
#define __ADC_H	
#include "sys.h"

// �궨��ע��
#define ADCDataLength 256   // ADC�������ݻ��������ȣ��̶�256�㣩
#define BaseVol 3.3f        // ADC��׼��ѹ����λ��V����Ӧ12λ������4095��

// �ⲿ��������ע��
extern uint16_t ADCData[ADCDataLength]; // �ⲿ����ADCԭʼ���ݻ�����
// ��������ע��
void MY_ADC_Init(void);                     // ADCģ�������ʼ��
void MY_ADC_GPIO_Init(void);                // ADC GPIO��ʼ��
void MY_ADC_Independent_Init(void);         // ADC1����ģʽ��ʼ��
void MY_ADC_DMA_Init(void);                 // DMA��ʼ��
void MY_ADC_DMA_NVIC_Init(void);            // DMA�ж����ȼ�����
void MY_ADC_TIM3_Init(float fs);            // TIM3����Դ��ʼ����ָ������Ƶ�ʣ�
float Set_SamplingFre(float fs);            // ���ò���Ƶ�ʣ�����ʵ��ֵ��
void MY_Get_Vol(float vol_data[ADCDataLength]); // ADCԭʼֵת��ѹֵ

#endif 
