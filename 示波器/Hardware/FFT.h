/**
  ******************************************************************************
  * @file           : FFT.h
  * @brief          : ��2ʱ���ȡFFT�㷨ͷ�ļ�������STM32F407��
  * @note           : ��֧�ֳ���Ϊ2���������ݵ�FFT�任����256��512��1024��2048��
  ******************************************************************************
  */
#ifndef __FFT_H__
#define __FFT_H__

#include "stm32f4xx.h"
#include "stdint.h"

/************************** �궨�� **************************/
#ifndef PI
#define PI              3.14159265358979323846f  // Բ���ʣ������ȸ��㣩
#endif

/************************** �������Ͷ��� **************************/
/**
 * @brief �����ṹ�嶨��
 */
typedef struct 
{
    float real;       // ʵ��
    float imag;       // �鲿
} complex;

/************************** ������ĺ������� **************************/
void fft(uint16_t N, complex f[]);                  // FFT���任
void ifft(uint16_t N, complex f[]);                 // FFT��任������������
float complex_abs_float(complex a);                 // ���㵥��������ģ
void FFT_Harmonic(float* harm, uint16_t* retbuf, uint16_t length); // ��ȡǰ7��г��
void c_plus(complex a, complex b, complex* c);      // �����ӷ�
void c_sub(complex a, complex b, complex* c);       // ��������

#endif /* __FFT_H__ */

