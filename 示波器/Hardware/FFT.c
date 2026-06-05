/**
  ******************************************************************************
  * @file           : FFT.c
  * @brief          : ��2ʱ���ȡFFT�㷨ʵ�֣�����STM32F407��
  * @note           : ���Ĺ��ܣ��������㡢FFT��/��任��г����ȡ
  *                   ��֧�ֳ���Ϊ2���������ݵ�FFT�任
  ******************************************************************************
  */
#include "FFT.h"
#include "math.h"

/************************** �궨�� **************************/
#define SWAP(a, b)  do{float tempr=(a);(a)=(b);(b)=tempr;}while(0) // ��ȫ������

/************************** ��̬�����������ڲ�ʹ�ã� **************************/
static void conjugate_complex(uint16_t n, complex in[], complex out[]); // ��������
static void c_mul(complex a, complex b, complex* c);                    // �����˷�
static void Wn_i(uint16_t n, uint16_t i, complex* Wn, char flag);       // ������ת����

/************************** �����������㺯�� **************************/
/**
 * @brief ���㵥��������ģ����ֵ��
 * @param a ���븴��
 * @return ������ģ���Ǹ���������
 */
float complex_abs_float(complex a) 
{
    return sqrt(a.real * a.real + a.imag * a.imag);
}

/**
 * @brief ���㸴���Ĺ���
 * @param n ���鳤��
 * @param in ���븴������
 * @param out ������������
 */
static void conjugate_complex(uint16_t n, complex in[], complex out[])
{
    uint16_t i = 0;
    for (i = 0; i < n; i++)
    {
        out[i].imag = -in[i].imag;
        out[i].real = in[i].real;
    }
}

/**
 * @brief �����ӷ���c = a + b
 * @param a ���븴��a
 * @param b ���븴��b
 * @param c �������c
 */
void c_plus(complex a, complex b, complex* c)
{
    c->real = a.real + b.real;
    c->imag = a.imag + b.imag;
}

/**
 * @brief ����������c = a - b
 * @param a ���븴��a
 * @param b ���븴��b
 * @param c �������c
 */
void c_sub(complex a, complex b, complex* c)
{
    c->real = a.real - b.real;
    c->imag = a.imag - b.imag;
}

/**
 * @brief �����˷���c = a �� b
 * @param a ���븴��a
 * @param b ���븴��b
 * @param c �������c
 */
static void c_mul(complex a, complex b, complex* c)
{
    c->real = a.real * b.real - a.imag * b.imag;
    c->imag = a.real * b.imag + a.imag * b.real;
}

/**
 * @brief ������ת����Wn^i
 * @param n FFT�任����
 * @param i ��ת����ָ��
 * @param Wn �����ת���Ӹ���
 * @param flag �任����1=FFT���任���鲿������0=IFFT��任���鲿����
 */
static void Wn_i(uint16_t n, uint16_t i, complex* Wn, char flag)
{
    Wn->real = cos(2 * PI * i / n);
    if (flag == 1)
        Wn->imag = -sin(2 * PI * i / n);  // FFT���任���鲿Ϊ��
    else if (flag == 0)
        Wn->imag = sin(2 * PI * i / n);   // IFFT��任���鲿Ϊ��
}

/************************** FFT�����㷨 **************************/
/**
 * @brief ��2ʱ���ȡFFT���任
 * @param N �任���ȣ�������2���������ݣ���256��512��1024��2048��
 * @param f ����������飺ʱ�������Ƶ�����
 */
void fft(uint16_t N, complex f[])
{
    complex t, wn;
    uint16_t i, j, k, m, n, l, r, M;
    uint16_t la, lb, lc;

    // 1. ����FFT�ֽ⼶�� M = log2(N)
    for (i = N, M = 1; (i = i / 2) != 1; M++);

    // 2. ��λ�����ţ����ط�ת��
    for (i = 1, j = N / 2; i <= N - 2; i++)
    {
        if (i < j)
        {
            t = f[j];
            f[j] = f[i];
            f[i] = t;
        }
        k = N / 2;
        while (k <= j)
        {
            j = j - k;
            k = k / 2;
        }
        j = j + k;
    }

    // 3. �������㣨M��������
    for (m = 1; m <= M; m++)
    {
        la = (uint16_t)pow(2, m);  // ÿ����ڵ�����2^m
        lb = la / 2;               // ÿ������ε�Ԫ��
        for (l = 1; l <= lb; l++)
        {
            r = (l - 1) * (uint16_t)pow(2, M - m);
            // �������з���
            for (n = l - 1; n < N - 1; n = n + la)
            {
                lc = n + lb;               // ���ε�Ԫ�½ڵ�����
                Wn_i(N, r, &wn, 1);        // ������ת���ӣ����任��
                c_mul(f[lc], wn, &t);      // t = f[lc] * wn
                c_sub(f[n], t, &(f[lc]));  // f[lc] = f[n] - t
                c_plus(f[n], t, &(f[n]));  // f[n] = f[n] + t
            }
        }
    }
}

/**
 * @brief FFT��任
 * @param N �任���ȣ�������2���������ݣ�
 * @param f ����������飺Ƶ�������ʱ�����
 */
void ifft(uint16_t N, complex f[])
{
    uint16_t i = 0;
    conjugate_complex(N, f, f);  // ȡ����
    fft(N, f);                   // ִ��FFT���任
    conjugate_complex(N, f, f);  // �ٴ�ȡ����
    // ��һ�������Ա任����N��
    for (i = 0; i < N; i++)
    {
        f[i].imag /= N;
        f[i].real /= N;
    }
}

/************************** г����ȡ���� **************************/
/**
 * @brief ��FFT�������ȡǰ7��г��
 * @param harm ���г�����飺żλ=���ȣ���λ=Ƶ������
 * @param retbuf ����FFT��ֵ����
 * @param length FFT�任����
 * @note harm����������16��Ԫ�أ�0=ֱ�����ȣ�1=0��2=1�η��ȣ�3=1��Ƶ��...��
 */
void FFT_Harmonic(float* harm, uint16_t* retbuf, uint16_t length)
{
    uint16_t max, i, j = 1;
    max = retbuf[1];

    // ������ֵ�������ڲο���δʵ��ʹ�ã�
    for (i = 2; i < length / 2; i++)
    {
        if (max < retbuf[i])
        {
            max = retbuf[i];
        }
    }

    // ֱ��������ż��λ0=���ȣ����λ1=Ƶ��0��
    harm[0] = retbuf[0] / (float)length / 2.0f;
    harm[1] = 0;

    // ��ȡǰ7��г����������ֵ4500���ɸ���ʵ�ʵ�����
    for (i = 1; i < length / 2 && j <= 7; i++)
    {
        if (retbuf[i] > 4500)
        {
            harm[2 * j] = retbuf[i];    // г������
            harm[2 * j + 1] = i;        // г��Ƶ������
            j++;
        }
    }

    // ʣ��г��λ�����㣨���������ݣ�
    for (; j <= 7; j++)
    {
        harm[2 * j] = 0.0f;
        harm[2 * j + 1] = 0.0f;
    }
}
