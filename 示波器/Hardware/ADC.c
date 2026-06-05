/**
  ******************************************************************************
  * @file           : ADC.c
  * @brief          : STM32F407 ADC1������PA1ͨ����
  * @note           : ����˵����TIM3����ADC���� �� DMA2_Stream0����ԭʼ���� �� ԭʼֵת��ѹֵ
  *                   ���Ĳ�����12λ�ֱ��ʡ���ͨ�����ⲿ������TIM3_TRGO����DMAѭ��ģʽ
  ******************************************************************************
  */
#include "stm32f4xx.h"
#include "delay.h"
#include <stdio.h>
#include "ADC.h"

// ȫ�ֱ���ע��
uint16_t ADCData[ADCDataLength];  // �洢ADCԭʼ�������ݣ�������ADCDataLength�궨�壨256��
uint8_t ADC_Sign = 0;             // ADC�ɼ���ɱ�־��0-δ��ɣ�1-DMA�������

/**
  * @brief  ADC GPIO��ʼ����PA1����Ϊģ�����룩
  * @param  ��
  * @retval ��
  * @note   ADC1��ͨ��1��ӦGPIOA��Pin1��ģ������ģʽ����������
  */
void MY_ADC_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // ʹ��GPIOAʱ�ӣ�STM32F4��GPIO������AHB1���ߣ�
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    // ����PA1Ϊģ������ģʽ
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;          // ѡ��PA1����
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;       // ģ������ģʽ��ADCר�ã�
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;   // ����������ģ���������������裩
    GPIO_Init(GPIOA, &GPIO_InitStructure);             // Ӧ�����õ�GPIOA
}

/**
  * @brief  ADC1����ģʽ��ʼ�������Ĳ������ã�
  * @param  ��
  * @retval ��
  * @note   ��ADCУ׼/��ѹ���������ã����������ܳ�ʼ��
  */
void MY_ADC_Independent_Init(void)
{
    // ʹ��ADC1ʱ�ӣ�ADC������APB2���ߣ�ʱ��Ƶ��84MHz��
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);

    /* 1. ����ADC������������ADC������ */
    ADC_CommonInitTypeDef ADC_CommonInitStruct;
    ADC_CommonInitStruct.ADC_Mode = ADC_Mode_Independent;                // ����ģʽ����ʹ��ADC1��
    ADC_CommonInitStruct.ADC_Prescaler = ADC_Prescaler_Div4;              // ADCԤ��Ƶ4��ADCʱ��=84/4=21MHz����36MHz��
    ADC_CommonInitStruct.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled; // ��ADC����DMA����ģʽ
    ADC_CommonInitStruct.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles; // ˫�������5��ADCʱ������
    ADC_CommonInit(&ADC_CommonInitStruct);                               // Ӧ�ù�����������

    /* 2. ����ADC1���Ĳ��� */
    ADC_InitTypeDef ADC_InitStructure;
    ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;                // 12λ�ֱ��ʣ�0~4095��
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;                         // �ر�ɨ��ģʽ����ͨ����
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;                   // �ر�����ת�������ⲿ��������ת����
    ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_Rising; // �����ش���ת��
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T3_TRGO; // ����Դ��TIM3��TRGO�¼�
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;                // �����Ҷ��루��12λ��Ч��
    ADC_InitStructure.ADC_NbrOfConversion = 1;                            // ����ת��ͨ������1
    ADC_Init(ADC1, &ADC_InitStructure);                                   // Ӧ�����õ�ADC1

    /* 3. ����ADC1����ͨ�� */
    // ������ADC1 �� ͨ��1 �� ����1 �� ����ʱ��15��ADCʱ������
    ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 1, ADC_SampleTime_15Cycles);

    /* 4. ʹ��ADC DMA��ADCģ�� */
    ADC_DMACmd(ADC1, ENABLE);               // ����ADC1��DMA����ת����ɺ󴥷�DMA��
    ADC_DMARequestAfterLastTransferCmd(ADC1, ENABLE); // �ؼ������һ��ת�����Դ���DMA����ѭ��ģʽ���裩
    ADC_Cmd(ADC1, ENABLE);                  // ʹ��ADC1ģ��
}

/**
  * @brief  DMA��ʼ����ADC1��DMA2_Stream0_Channel0�����赽�ڴ棩
  * @param  ��
  * @retval ��
  * @note   DMA2_Stream0��Channel0��ӦADC1��ѭ��ģʽ����ԭʼ���ݵ�ADCData����
  */
void MY_ADC_DMA_Init(void)
{
    // ʹ��DMA2ʱ�ӣ�DMA2������AHB1���ߣ�
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);

    DMA_InitTypeDef DMA_InitStructure;
    DMA_DeInit(DMA2_Stream0);  // ��λDMA2_Stream0��Ĭ������

    // ����DMA���Ĳ���
    DMA_InitStructure.DMA_Channel = DMA_Channel_0;          // ѡ��ͨ��0����ӦADC1��
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;  // �����ַ��ADC1���ݼĴ���
    DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)ADCData;      // �ڴ��ַ��ADCԭʼ���ݻ�����
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory; // ���ݷ���������ڴ�
    DMA_InitStructure.DMA_BufferSize = ADCDataLength;       // �������ݳ��ȣ�ADCDataLength��1024��
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable; // �����ַ���������̶�ADC1->DR��
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable; // �ڴ��ַ���������ADCData���飩
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord; // �������ݿ��ȣ����֣�16λ��
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;       // �ڴ����ݿ��ȣ����֣�16λ��
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;         // ѭ��ģʽ���������Զ�������
    DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh; // ���ȼ�������
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;  // �ر�FIFOģʽ��ֱ�Ӵ��䣩
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull; // FIFO��ֵ���������ر�FIFOʱ��Ч��
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;       // �ڴ�ͻ�������δ���
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;   // ����ͻ�������δ���
	
    DMA_Init(DMA2_Stream0, &DMA_InitStructure); // Ӧ�����õ�DMA2_Stream0

    // ʹ��DMA��������ж�
    DMA_ClearFlag(DMA2_Stream0, DMA_IT_TCIF0); // �����������жϱ�־�������󴥷���
    DMA_ITConfig(DMA2_Stream0, DMA_IT_TC, ENABLE); // ʹ�ܴ�������ж�
    DMA_Cmd(DMA2_Stream0, ENABLE); // ʹ��DMA2_Stream0
}

/**
  * @brief  DMA�ж����ȼ�����
  * @param  ��
  * @retval ��
  * @note   �жϷ���2��2λ��ռ+2λ��Ӧ����DMA2_Stream0�ж�������ȼ�
  */
void MY_ADC_DMA_NVIC_Init(void)
{
    // �����жϷ���Ϊ2����ռ���ȼ�0~3�������ȼ�0~3��
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = DMA2_Stream0_IRQn; // ѡ��DMA2_Stream0�ж�ͨ��
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0; // ��ռ���ȼ���0����ߣ�
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;        // �����ȼ���0����ߣ�
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;           // ʹ�ܸ��ж�ͨ��
    NVIC_Init(&NVIC_InitStruct); // Ӧ���ж�����
}

/**
  * @brief  TIM3��ʼ����ADC1���ⲿ����Դ��
  * @param  fs: Ŀ�����Ƶ�ʣ���λ��Hz��
  * @retval ��
  * @note   TIM3ʱ��=84MHz��ͨ������PSC/ARR����ָ��Ƶ�ʵ�TRGO�����ź�
  */
void MY_ADC_TIM3_Init(float fs)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    // ʹ��TIM3ʱ�ӣ�TIM3������APB1���ߣ�ʱ��Ƶ��84MHz��
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);       

    TIM_Cmd(TIM3, DISABLE); // ����ǰ��ʧ��TIM3���������ù����д���ADC��
    TIM_TimeBaseStructInit(&TIM_TimeBaseStructure); // ��ʼ��TIM_TimeBaseStructureΪĬ��ֵ

    // ����TIM3��������������Ҫ�PSC/ARR��Set_SamplingFre���ã�
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; // ʱ�ӷ�Ƶ������Ƶ
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; // ����ģʽ�����ϼ���
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0; // �ظ���������0�����ظ���
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure); // Ӧ�����õ�TIM3

    // ѡ��TIM3�ĸ����¼���ΪTRGO����Դ������ADCת����
    TIM_SelectOutputTrigger(TIM3, TIM_TRGOSource_Update);
    TIM_UpdateDisableConfig(TIM3, DISABLE); // ���������¼������裩

    Set_SamplingFre(fs); // ���ú������ò���Ƶ�ʣ�PSC/ARR��
}

/**
  * @brief  ����ADC����Ƶ�ʣ�ͨ������TIM3��PSC��ARR��
  * @param  fs: Ŀ�����Ƶ�ʣ���λ��Hz��
  * @retval float: ʵ�����õĲ���Ƶ�ʣ���PSC/ARRΪ������������Ŀ��ֵ���в��죩
  * @note   TIM3ʱ��=84MHz����ʽ������Ƶ�� = 84MHz / ((PSC+1)*(ARR+1))
  */
float Set_SamplingFre(float fs)
{
    uint32_t psc = 1;  // Ԥ��Ƶ����ʼֵ��TIM3_PSC�Ĵ���ֵ=psc-1��
    uint32_t arr = 1;  // �Զ���װ��ֵ��ʼֵ��TIM3_ARR�Ĵ���ֵ=arr-1��

    // �ȹر�TIM3���������ù����д���ADC
    TIM_Cmd(TIM3, DISABLE);

    // ѭ������PSC��ARR��ȷ��ARR �� 65535��16λ���������ֵ��
    do
    {
        arr = 84000000 / (fs * psc);  // ����ARRֵ������ֵ��
        psc++;                        // Ԥ��Ƶ��������ֱ��ARR��65535
    } while (arr > 65535);            // ��֤ARR��16λ��Χ��
    psc--;                            // ���˵����һ����ЧPSCֵ

    // ����ʵ�ʲ���Ƶ�ʣ������Ĵ���ֵ-1��Ӱ�죩
    fs = (float)84000000 / (psc * arr);

    // ����TIM3ʵ�ʵ�ARR��PSC����������0��ʼ���ʼĴ���ֵ=����ֵ-1��
    TIM3->ARR = arr - 1;  // �����Զ���װ��ֵ
    TIM3->PSC = psc - 1;  // ����Ԥ��Ƶ��

    // ����ʵ�ʲ���Ƶ��
    return fs;
}

/**
  * @brief  ADCԭʼ����ת��Ϊ��ѹֵ
  * @param  vol_data: ��ѹֵ������飨����=ADCDataLength��
  * @retval ��
  * @note   ����ʽ�ɼ����ȴ�DMA������ɺ󣬽�12λԭʼֵת��Ϊ0~3.3V�ĵ�ѹֵ
  */
void MY_Get_Vol(float vol_data[ADCDataLength])
{
    // ����ADC�ɼ���ɱ�־��׼����ʼ��һ�βɼ���
    ADC_Sign = 0;
    // ����TIM3������ADC��ʼ�ɼ���TIM3�����¼�����ADCת����
    TIM_Cmd(TIM3, ENABLE);
    // �����ȴ��ɼ���ɣ�DMA�жϷ���������λADC_Sign��
    while (ADC_Sign == 0);

    // ����ADCԭʼ���ݣ�ת��Ϊ��ѹֵ
    for (uint32_t count = 0; count < ADCDataLength; count++)
    {
        // ADCԭʼֵ����12λ��Ч �� ȡ��16λ�����ݼĴ������ȣ��� ����4095��0xFFF���� ���Ի�׼��ѹ3.3V
        vol_data[count] = (float)(ADCData[count] & 0x0000ffff) / 0xfff * BaseVol;
    }
}

/**
  * @brief  DMA2_Stream0�жϷ�������ADC���ݴ�������жϣ�
  * @param  ��
  * @retval ��
  * @note   ������ɺ�ر�TIM3����λ�ɼ���ɱ�־��֪ͨ������������
  */
void DMA2_Stream0_IRQHandler(void)
{
    // ���DMA2_Stream0��������жϱ�־�������ֶ������������ظ�������
    DMA_ClearITPendingBit(DMA2_Stream0, DMA_IT_TCIF0);
    TIM_Cmd(TIM3, DISABLE);  // �ر�TIM3��ֹͣ����ADCת��
    ADC_Sign = 1;            // ��λ�ɼ���ɱ�־�����MY_Get_Vol������
}

/**
  * @brief  ADCģ�������ʼ��
  * @note   ��ʼ�����̣�GPIO �� ADC1 �� DMA �� NVIC �� TIM3��Ĭ��5000Hz�����ʣ�
  * @param  ��
  * @retval ��
  */
void MY_ADC_Init(void)
{
    MY_ADC_GPIO_Init();            // ��һ������ʼ��GPIO��PA1ģ�����룩
    MY_ADC_Independent_Init();     // �ڶ�������ʼ��ADC1���Ĳ���
    MY_ADC_DMA_Init();             // ����������ʼ��DMA���ݴ���
    MY_ADC_DMA_NVIC_Init();        // ���Ĳ�����ʼ��DMA�ж����ȼ�
    MY_ADC_TIM3_Init(5000);        // ���岽����ʼ��TIM3��Ĭ��5kHz�����ʣ�
}
