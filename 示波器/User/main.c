/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : ����STM32F407ZBT6+SSD1963 TFT-LCD�ļ�������ʾ�������ĳ���
  * @note           : ���Ĺ��ܣ�ʱ������ʾ��Ƶ�׷�����������ʾ��PS2���̿���
  ******************************************************************************
  */
#include "stm32f4xx.h"  
#include "delay.h"          // F407�������ʱ����
#include "TFT_LCD.h"        // SSD1963 TFT������800*480��
#include "adc.h"            // ADC������12λ��DMA+TIM3����������256��
#include "math.h"           // FFT��ѧ������
#include "stdarg.h"         // ��ʽ����ӡ�ɱ����
#include "FFT.h"			// FFT�任������256��
#include "Drive_PS2.h"      // PS2����������4�����ܰ�����
#include <stdio.h>

/************************** ���ĺ궨�� **************************/
#define MAX_FRE_SAM   768000.0f  // ADC������Ƶ��(Hz) - ������F407ʱ��
#define MIN_FRE_SAM   256.0f     // ADC��С����Ƶ��(Hz) - ����TIM3���
#define TFT_WIDTH     800        // TFT��Ļ����
#define TFT_HEIGHT    480        // TFT��Ļ�߶�
#define REFRESH_MS    50         // ����ˢ�¼��(ms) - ƽ������������Դռ��
#define LEFT_MARGIN   0          // ������ƫ�����أ�0=��ƫ�ƣ�
#define FILTER_SIZE   8          // ���Ʋ���С，减小滤波窗口以保留更多波形细节
#define FREQ_ERR_THRESHOLD 10.0f // Ƶ���仯���ֵ(Hz)，增大阈值以减少频率跟踪的频率

/************************** �ⲿ�������� **************************/
extern uint16_t ADCData[ADCDataLength];  // ADCԭʼ�������ݻ�����������256��
extern u8 Ps2KeyValue;                   // PS2���̰���ֵ��KeyValue_1~4��Ч��

/************************** ȫ�ֱ������壨���ģ� **************************/
float VOL[ADCDataLength];                // ADC����ֵת����ĵ�ѹ����(V)
float filtered_VOL[ADCDataLength];        // ���Ʋ���后的数据
complex fft_data[ADCDataLength];         // FFT�����ø�������
float Fre_Sam = 2560.0f;                 // ADC��ʼ����Ƶ��(Hz)
float Fre;                               // �����ź�ʵ��Ƶ��(Hz)

// ��ʾ/����״̬��־
uint8_t show_wave = 1;                   // ��ʾ״̬��1=ʱ���� 0=������ʾ
uint8_t adc_stop = 0;                    // �ɼ�״̬��0=���� 1=��ͣ
uint8_t show_spec = 0;                   // ��ʾģʽ��0=ʱ�� 1=Ƶ��
uint8_t freq_track = 2;                  // Ƶ�ʸ��٣�2=�״� 1=��� 0=����

// ������ʾ����
float wave_point = 16.0f;                // �����ڲ����������̶�16��/���ڣ�
float wave_num = 4.0f;                   // ��Ļ��ʾ�������������̶�4�����ڣ�
float vpp = 3.3f, min_volt = 0.0f;       // ���η��ֵ/��С��ѹ - ����Y��ӳ��

// ��������/ģʽ�л���־
uint8_t ps2_key_press = 0;               // PS2����������־
uint8_t mode_changed = 1;                // ģʽ�л���־������������

/************************** �������� **************************/
void Init_ALL(void);                     // �����ܳ�ʼ��
void TFT_Show_Wave(void);                // ����ʱ����
void TFT_Show_Param(float fre_sam);      // ��ʾ�źŲ���
void TFT_Show_SPEC(float fre_sam);       // ����Ƶ��ͼ
float Get_Signal_Freq(void);             // FFT�����ź�Ƶ��
void Auto_Track_Freq(void);              // �Զ������ź�Ƶ�ʣ�У׼�����ʣ�
uint8_t Judge_Wave_Type(void);           // ����г���жϲ�������
void TFT_Printf(uint16_t x, uint16_t y, uint16_t color, char *format, ...); // ��Ļ��ʽ����ӡ
void Apply_Moving_Average(float input[], float output[], uint16_t length, uint8_t filter_size); // �������Ʋ���

/************************** �������������߼��� **************************/
int main(void)
{
	SystemInit();					     // ϵͳʱ�ӳ�ʼ��    
	delay_init(100);                      // ��ʼ����ʱ��ϵͳʱ��200MHz��

    Init_ALL();                          // ��ʼ�����裺TFT/PS2/ADC
    LCD_Clear(Black);                    // ��ʼ����������ɫ������
    
    float sam_freq = 0.0f;               // ��ǰʵ�ʲ���Ƶ��
    uint8_t curr_key = 0;                // ��ǰ����ֵ
    
    while (1)                            // ��ѭ��
    {
        // ===================== PS2����ɨ���빦��ӳ�� =====================
        MyPs2KeyScan();                  // ɨ��PS2����
        curr_key = Ps2KeyValue;
        
        // ������������
        if(curr_key != KeyValue_Null && !ps2_key_press)
        {
            ps2_key_press = 1;
            Delay_ms(20);                // Ӳ������
            
            // ��������ӳ�䣨������4�����İ�����
            switch(curr_key)
            {
                case KeyValue_1:         // 1�����л�����/������ʾ
                    if(show_spec == 1) show_spec = 0;
                    else show_wave = !show_wave;
                    mode_changed = 1;
                    break;
                    
                case KeyValue_2:         // 2������ͣ/�����ɼ�
                    adc_stop = !adc_stop;
                    break;
                    
                case KeyValue_3:         // 3�����л�ʱ��/Ƶ����ʾ
                    show_spec = !show_spec;
                    mode_changed = 1;
                    break;
                    
                case KeyValue_4:         // 4�������´���Ƶ�ʸ���
                    freq_track = 2;
                    adc_stop = 0;
                    mode_changed = 1;
                    break;
            }
            Delay_ms(20);
        }
        else if(curr_key == KeyValue_Null)
        {
            ps2_key_press = 0;           // �����ɿ������ñ�־
        }

        // ===================== ADC�ɼ���Ƶ�ʸ��� =====================
        if(adc_stop == 0)                // ����ͣ״̬��ִ�вɼ�
        {
            static float last_freq = 0.0f; // 上一次测量的频率
            static float last_sam_freq = 0.0f; // 上一次的采样频率
            
            float current_freq = Get_Signal_Freq();     // FFT���㵱ǰ�ź�Ƶ��
            
            // 频率平滑处理
            Fre = 0.7f * Fre + 0.3f * current_freq;
            
            // 检查频率变化是否超过阈值
            if((fabs(Fre - last_freq) > FREQ_ERR_THRESHOLD || freq_track == 2) && Fre > 0) // 添加频率有效性检查
            {
                // �״�Ƶ���Զ����٣�У׼�����ʣ�
                if(freq_track == 2)    
                {
                    TFT_Printf(10, 450, Yellow, "............AUTO FREQUENCY TRACKING..............");
                    Auto_Track_Freq();                   // �Զ�У׼������
                    if(Fre > 0) // 确保频率有效
                    {
                        sam_freq = Fre * wave_point;         // ����Ŀ������ʣ�16��/���ڣ�
                        
                        // �����ʱ߽籣��
                        sam_freq = (sam_freq > MAX_FRE_SAM) ? MAX_FRE_SAM : sam_freq;
                        sam_freq = (sam_freq < MIN_FRE_SAM) ? MIN_FRE_SAM : sam_freq;
                        
                        wave_point = sam_freq / Fre;         // ����ʵ�ʲ�������
                        freq_track = 1;                      // ��Ǹ������
                    }
                }
                else
                {
                    // 当频率变化超过阈值时，更新采样频率
                    if(Fre > 0) // 确保频率有效
                    {
                        sam_freq = Fre * wave_point;
                        sam_freq = (sam_freq > MAX_FRE_SAM) ? MAX_FRE_SAM : sam_freq;
                        sam_freq = (sam_freq < MIN_FRE_SAM) ? MIN_FRE_SAM : sam_freq;
                        wave_point = sam_freq / Fre;
                    }
                }
                
                // 更新采样频率
                if(fabs(sam_freq - last_sam_freq) > 100.0f) // 只有当采样频率变化较大时才更新
                {
                    Set_SamplingFre(sam_freq);   // ����ADC����Ƶ��
                    last_sam_freq = sam_freq;
                }
                
                last_freq = Fre;
            }
            
            // �ɼ��źŲ����㲨�β���
            MY_Get_Vol(VOL);             // ADCԭʼֵת��ѹֵ(V)
            
            // ���㲨�η��ֵ/��С��ѹ�����״θ�����ɺ�ִ�У�
            if(freq_track == 1) 
            {
                // ���Ʋ���
                Apply_Moving_Average(VOL, filtered_VOL, ADCDataLength, FILTER_SIZE);
                
                float max = 0.0f, min = 3.3f;
                for(int i = 0; i < ADCDataLength; i++) // 使用全部256个点
                {
                    max = (filtered_VOL[i] > max) ? filtered_VOL[i] : max;
                    min = (filtered_VOL[i] < min) ? filtered_VOL[i] : min;
                }
                min_volt = min;          
                vpp = max - min;         
                freq_track = 0;          // ��ǽ���������ʾ
            }
        }
        
        // ===================== ��ʾģʽ�л� =====================
        if(show_spec == 1)               // Ƶ����ʾģʽ
        {
            TFT_Show_SPEC(sam_freq);
            continue;
        }
        
        // ��ͨ��ʾģʽ��ʱ����/����
        show_wave ? TFT_Show_Wave() : TFT_Show_Param(sam_freq);
    }
}

/************************** �����ܳ�ʼ�� **************************/
void Init_ALL(void)
{
    // �жϷ��飺2λ��ռ���ȼ���2λ��Ӧ���ȼ�������ADC/DMA/PS2��
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); 
    
    // Ӳ����ʼ�����������裩
    TFT_LCD_Init();           // TFT��Ļ��ʼ��
    PS2_Keyboard_Init();      // PS2���̳�ʼ��
    MY_ADC_Init();            // ADC��ʼ����DMA+TIM3������
}

/************************** ����ʱ���� **************************/
void TFT_Show_Wave(void)
{
    static uint8_t refresh_flag = 0;
    static uint8_t pause_drawn = 0;
    
    // ��ͣ���ƣ����״λ��ƣ�����ֱ�ӷ���
    if(adc_stop == 1)
    {
        if(!pause_drawn) pause_drawn = 1;
        else return;
    }
    else pause_drawn = 0;

    // ˢ�¼�����ƣ�����CPUռ�ã�
    if(refresh_flag == 0 && !mode_changed)
    {
        delay_ms(REFRESH_MS);
        refresh_flag = 1;
        return;
    }
    refresh_flag = 0;

    // ����������ģʽ�л�ʱȫ�壬������岨������
    if(mode_changed)
    {
        LCD_FillArea(0, 0, TFT_WIDTH-1, TFT_HEIGHT-1, Black); 
        mode_changed = 0;
        delay_ms(10); // �����ӳ٣�������˸
    }
    else
    {
        LCD_FillArea(0, 35, TFT_WIDTH-1, TFT_HEIGHT-1, Black); // ����������
    }

    // ����X�Ჽ�����ܿ��� / �ܲ���������4���ڡ�16�㣩
    float x_step = (TFT_WIDTH - LEFT_MARGIN) / (wave_point * wave_num);
    
    // ���Ʋ���
    Apply_Moving_Average(VOL, filtered_VOL, ADCDataLength, FILTER_SIZE);
    
    // �Ҳ�����ʼ�㣨����������أ�
    int start_idx = 0;
    float mid_volt = vpp / 2 + min_volt;
    int best_start_idx = 0;
    int best_match_count = 0;
    
    // 寻找最佳的上升沿起始点
    for(int i = 0; i < ADCDataLength - 3; i++)
    {
        // 检查上升沿
        if(filtered_VOL[i] < mid_volt && filtered_VOL[i+1] < mid_volt && 
           filtered_VOL[i+2] > mid_volt && filtered_VOL[i+3] > mid_volt)
        {
            // 计算连续上升的点数，选择最明显的上升沿
            int match_count = 0;
            for(int j = i; j < i+4; j++)
            {
                if(j+1 < ADCDataLength && filtered_VOL[j+1] > filtered_VOL[j])
                {
                    match_count++;
                }
            }
            
            if(match_count > best_match_count)
            {
                best_match_count = match_count;
                best_start_idx = i;
            }
        }
    }
    
    // 如果找到合适的起始点，使用它
    if(best_match_count > 0)
    {
        start_idx = best_start_idx;
    }
    else
    {
        // 如果没有找到合适的上升沿，使用默认起始点
        start_idx = 0;
    }

    // ��ʼ��������㣨Y��ӳ�䣺��ѹ����Ļ���꣬��ĻY������Ϊ����
    float last_x = LEFT_MARGIN;
    float last_y = TFT_HEIGHT - ((filtered_VOL[start_idx] - min_volt) / vpp * (TFT_HEIGHT - 35));
    last_y = (last_y < 35) ? 35 : last_y;       // �߽籣������������Ļ
    last_y = (last_y > TFT_HEIGHT-1) ? TFT_HEIGHT-1 : last_y;

    // ���Ʋ����߶Σ�C90���ݣ�ѭ��������ǰ������
    int i;          
    float curr_x;        
    LCD_SetTextColor(Green); // ������ɫ����ɫ
    
    for(i = start_idx + 1, curr_x = last_x + x_step; 
        i < start_idx + (wave_point * wave_num) && i < ADCDataLength; 
        i++, curr_x += x_step)
    {
        // ���㵱ǰ��Y���꣨��ѹ����Ļ���꣩���ø���后的数据
        float curr_y = TFT_HEIGHT - ((filtered_VOL[i] - min_volt) / vpp * (TFT_HEIGHT - 35));
        curr_y = (curr_y < 35) ? 35 : curr_y;
        curr_y = (curr_y > TFT_HEIGHT-1) ? TFT_HEIGHT-1 : curr_y;

        // X��߽籣��
        last_x = (last_x < LEFT_MARGIN) ? LEFT_MARGIN : last_x;
        last_x = (last_x > TFT_WIDTH-1) ? TFT_WIDTH-1 : last_x;
        curr_x = (curr_x < LEFT_MARGIN) ? LEFT_MARGIN : curr_x;
        curr_x = (curr_x > TFT_WIDTH-1) ? TFT_WIDTH-1 : curr_x;

        // �����߶Σ���һ�����ǰ�㣩
        LCD_DrawuniLine((uint16_t)last_x, (uint16_t)last_y, (uint16_t)curr_x, (uint16_t)curr_y);
        
        // ������һ������
        last_x = curr_x;
        last_y = curr_y;
    }
    
    // ���Ʊ����������״γ�ʼ����
    static uint8_t title_init = 0;
    if(!title_init)
    {
        LCD_FillArea(0, 0, TFT_WIDTH-1, 34, Black);
        TFT_Printf(10, 5, White, "Time Domain Wave | Fre: %.1f Hz", Fre);
        title_init = 1;
    }
}


/************************** ��ʾ�źŲ��� **************************/
void TFT_Show_Param(float fre_sam) 
{
    static uint8_t pause_drawn = 0;
    static uint8_t param_init = 0;
    
    // ��ͣ���ƣ����״λ��ƣ���������
    if(adc_stop == 1)
    {
        if(!pause_drawn) pause_drawn = 1;
        else return;
    }
    else pause_drawn = 0;

    // ˢ�¼������
    static uint8_t refresh_flag = 0;
    if(refresh_flag == 0 && !mode_changed && adc_stop == 0)
    {
        delay_ms(REFRESH_MS);
        refresh_flag = 1;
        return;
    }
    refresh_flag = 0;

    // ģʽ�л���ȫ�岢���ó�ʼ����־
    if(mode_changed)
    {
        LCD_FillArea(0, 0, TFT_WIDTH-1, TFT_HEIGHT-1, Black); 
        mode_changed = 0;
        param_init = 0;
        delay_ms(20);
    }
    
    // ��̬�������ƣ����״�ִ�У�
    if(!param_init)
    {
        TFT_Printf(200, 10, White, "STM32F407 Oscilloscope V1.0");
        TFT_Printf(50, 50, White, "Signal Parameters");    
        
        // �̶��ı���������һ�Σ�
        TFT_Printf(50, 100, Yellow, "Signal Frequency   :  %.1f Hz", Fre);
        TFT_Printf(50, 150, Yellow, "Sampling Frequency :  %.1f Hz", fre_sam);
        TFT_Printf(50, 200, Cyan,   "Peak-to-Peak (VPP) :  %.3f V", 0.0f);
        TFT_Printf(50, 250, Cyan,   "Max Voltage        :  %.3f V", 0.0f);
        TFT_Printf(50, 300, Cyan,   "Min Voltage        :  %.3f V", 0.0f);   
        TFT_Printf(50, 350, Magenta, "Duty Cycle        :  %.0f %%", 0.0f);   
        TFT_Printf(50, 400, Green,   "Waveform Type     :  ");
        
        param_init = 1;
    }
    
    // ��̬�������㣨������ʱ���£�
    static float max_v, min_v, duty;
    static uint8_t wave_type;
    if(adc_stop == 0)
    {
        // ���Ʋ���
        Apply_Moving_Average(VOL, filtered_VOL, ADCDataLength, FILTER_SIZE);
        
        // �������/��С��ѹ
        max_v = 0.0f, min_v = 3.3f;
        for(int i = 0; i < ADCDataLength; i++)
        {
            max_v = (filtered_VOL[i] > max_v) ? filtered_VOL[i] : max_v;
            min_v = (filtered_VOL[i] < min_v) ? filtered_VOL[i] : min_v;
        }
        
        // ����ռ�ձ���于上升沿和下降沿
        float threshold = (max_v - min_v) * 0.5f + min_v;
        uint16_t high_count = 0;
        uint16_t total_cycles = 0;
        uint16_t last_state = (filtered_VOL[0] > threshold) ? 1 : 0;
        uint16_t state_start = 0;
        
        for(int i = 1; i < ADCDataLength; i++)
        {
            uint16_t current_state = (filtered_VOL[i] > threshold) ? 1 : 0;
            if(current_state != last_state)
            {
                if(last_state == 1)
                {
                    high_count += i - state_start;
                }
                total_cycles += i - state_start;
                state_start = i;
                last_state = current_state;
            }
        }
        
        // 处理最后一个状态
        if(last_state == 1)
        {
            high_count += ADCDataLength - state_start;
        }
        total_cycles += ADCDataLength - state_start;
        
        // 计算占空比
        if(total_cycles > 0)
        {
            duty = (float)high_count / total_cycles * 100.0f;
        }
        else
        {
            duty = 0.0f;
        }
        
        // �жϲ�������
        wave_type = Judge_Wave_Type();
    }
    
    // ˢ�¶�̬������������/�״���ͣʱ���£�
    if(adc_stop == 0 || !pause_drawn)
    {
        // �嶯̬���򱳾�
        LCD_FillArea(400, 100, 530, 130, Black); 
        LCD_FillArea(400, 150, 530, 180, Black); 
        LCD_FillArea(400, 200, 500, 230, Black); 
        LCD_FillArea(400, 250, 500, 280, Black); 
        LCD_FillArea(400, 300, 500, 330, Black); 
        LCD_FillArea(350, 350, 410, 380, Black); 
        LCD_FillArea(350, 400, 600, 450, Black); 
        
        // ��ӡ��̬����
        TFT_Printf(400, 100, Yellow, "%.1f", Fre);                  
        TFT_Printf(400, 150, Yellow, "%.1f", fre_sam);             
        TFT_Printf(400, 200, Cyan,   "%.3f", max_v - min_v);           
        TFT_Printf(400, 250, Cyan,   "%.3f", max_v);                  
        TFT_Printf(400, 300, Cyan,   "%.3f", min_v);                  
        TFT_Printf(360, 350, Magenta, "%.0f", duty);
        
        // ��ӡ��������
        char wave_name[32] = {0};
        switch(wave_type)
        {
            case 0: sprintf(wave_name, "Sine Wave"); break;
            case 1: sprintf(wave_name, "Triangular Wave"); break;
            case 2: sprintf(wave_name, "Square Wave"); break;
            case 3: sprintf(wave_name, "Sawtooth Wave"); break;
        }
        TFT_Printf(360, 400, Green, "%s", wave_name);               
    }
}

/************************** ����Ƶ��ͼ **************************/
void TFT_Show_SPEC(float fre_sam)
{
    static uint8_t refresh_flag = 0;  
    static uint8_t pause_drawn = 0;
    static uint8_t axis_init = 0;       
    static uint8_t title_init = 0;  
	
    // ��ͣ���ƣ����״λ���
    if(adc_stop == 1)
    {
        if(!pause_drawn) pause_drawn = 1;
        else return;
    }
    else pause_drawn = 0;

    // ˢ�¼������
    if(refresh_flag == 0 && !mode_changed)
    {
        delay_ms(REFRESH_MS);   
        refresh_flag = 1;             
        return;                       
    }

    // �����߼�
    if(mode_changed)
    {
        LCD_Clear(Black);                
        mode_changed = 0;
        axis_init = 0;                  
        title_init = 0;             
        refresh_flag = 0;
        delay_ms(10);
    }
    else
    {
        LCD_Appoint_Clear(103, 50, 700, 430, Black); // ����Ƶ������
    }

    // FFT���㣨������ʱִ�У�
    if(adc_stop == 0)
    {
        // ʱ������ת����
        for (uint16_t i = 0; i < ADCDataLength; i++)
        {
            fft_data[i].real = VOL[i];
            fft_data[i].imag = 0.0f;
        }
        
        // FFT�任 + ��ֵ���� + ��һ��
        fft(ADCDataLength, fft_data);
        for (uint16_t i = 0; i < ADCDataLength; i++)
        {
            fft_data[i].real = sqrt(fft_data[i].real * fft_data[i].real + fft_data[i].imag * fft_data[i].imag);
        }
        fft_data[0].real /= ADCDataLength;          
        for (uint16_t i = 1; i < ADCDataLength; i++)
        {
            fft_data[i].real = fft_data[i].real / ADCDataLength * 2.0f;
        }
    }

    // Ƶ�׻��Ʋ���
    const uint16_t SPEC_X_START = 100;   // Ƶ��X��ʼ����
    const uint16_t SPEC_X_END = 700;     // Ƶ��X��������
    const uint16_t SPEC_Y_TOP = 50;      // Ƶ��Y��������
    const uint16_t SPEC_Y_BOTTOM = 430;  // Ƶ��Y�ײ�����
    const float Y_RANGE = SPEC_Y_BOTTOM - SPEC_Y_TOP; 
    const float AMP_SCALE = Y_RANGE * 0.9f;       // ��ֵ����ϵ��

    // X�����ţ�Ƶ�ʵ����Ļ����
    float x_scale = (float)(SPEC_X_END - SPEC_X_START) / (ADCDataLength/2);

    // ��ʼ���������
    uint16_t last_x = SPEC_X_START;
    uint16_t last_y = SPEC_Y_BOTTOM - (uint16_t)(fft_data[1].real * AMP_SCALE);
    last_y = (last_y < SPEC_Y_TOP) ? SPEC_Y_TOP : last_y;
    last_y = (last_y > SPEC_Y_BOTTOM) ? SPEC_Y_BOTTOM : last_y;

    // ����Ƶ�����ߣ���ɫ��
    LCD_SetTextColor(Red); 
    for(int i = 2; i < ADCDataLength/2; i++)
    {
        uint16_t curr_x = SPEC_X_START + (uint16_t)(i * x_scale);
        if(curr_x > SPEC_X_END) break; 

        uint16_t curr_y = SPEC_Y_BOTTOM - (uint16_t)(fft_data[i].real * AMP_SCALE);
        curr_y = (curr_y < SPEC_Y_TOP) ? SPEC_Y_TOP : curr_y;
        curr_y = (curr_y > SPEC_Y_BOTTOM) ? SPEC_Y_BOTTOM : curr_y;

        LCD_DrawuniLine(last_x, last_y, curr_x, curr_y);
        last_x = curr_x;
        last_y = curr_y;
    }

    // ���������ᣨ���״�ִ�У�
	if (!axis_init)
	{
		LCD_SetTextColor(White); 
		// X�ᣨˮƽ��
		LCD_DrawuniLine(SPEC_X_START, SPEC_Y_BOTTOM, SPEC_X_END, SPEC_Y_BOTTOM);
		// Y�ᣨ��ֱ��
		LCD_DrawuniLine(SPEC_X_START, SPEC_Y_TOP, SPEC_X_START, SPEC_Y_BOTTOM);
		
		// X��̶ȣ�ÿ100����1����
		for(uint16_t x = SPEC_X_START + 100; x <= SPEC_X_END; x += 100)
		{
			LCD_DrawuniLine(x, SPEC_Y_BOTTOM, x, SPEC_Y_BOTTOM + 5);
		}
		
		// Y��̶ȣ�ÿ50����1��������룩
		for(uint16_t y = SPEC_Y_BOTTOM - 50; y >= SPEC_Y_TOP; y -= 50)
		{
			uint16_t x_start = (SPEC_X_START >= 10) ? (SPEC_X_START - 10) : 0;
			LCD_DrawuniLine(x_start, y, SPEC_X_START, y);
		}
		axis_init = 1; 
	}
    
    // ���Ʊ��⣨���״�ִ�У�
    if (!title_init)
    {
        LCD_Appoint_Clear(0, 0, TFT_WIDTH-1, 40, Black);
        TFT_Printf(10, 10, White, "Frequency Spectrum | Sam Fre: %.1f Hz", fre_sam);
        title_init = 1;
    }

    refresh_flag = 0;
}

/************************** FFT�����ź�Ƶ�� **************************/
float Get_Signal_Freq(void)
{
    float freq = 0;
    float fft_max = 0;
    uint16_t max_idx = 1;

    // ���ò���Ƶ�ʲ��ɼ�����
    Set_SamplingFre(Fre_Sam);
    MY_Get_Vol(VOL);
    
    // ���Ʋ���
    Apply_Moving_Average(VOL, filtered_VOL, ADCDataLength, FILTER_SIZE);
    
    // ʱ��ת������FFT���ø���
    for (uint16_t i = 0; i < ADCDataLength; i++)
    {
        // �������ӣ���ȥƵ���ܵ���
        float window = 0.5f * (1.0f - cos(2.0f * PI * i / (ADCDataLength - 1)));
        fft_data[i].real = filtered_VOL[i] * window;
        fft_data[i].imag = 0.0f;           
    }
    fft(ADCDataLength, fft_data);
    
    // �����ֵ��������ֵƵ��
    for (uint16_t i = 0; i < ADCDataLength; i++)
    {
        VOL[i] = sqrt(fft_data[i].real * fft_data[i].real + fft_data[i].imag * fft_data[i].imag);
    }
    // ��ֵ��һ��
    VOL[0] /= ADCDataLength;          
    for (uint16_t i = 1; i < ADCDataLength; i++) 
    {
        VOL[i] = VOL[i] / ADCDataLength * 2.0f;
    }
    
    // ������ֵ��Ӧ��Ƶ�㣨����ֱ��������
    for (uint16_t i = 1; i < ADCDataLength / 2; i++)
    {
        if (VOL[i] > fft_max)
        {
            fft_max = VOL[i];
            max_idx = i;
        }
    }
    
    // �������ز����С��ֵ���λ��ȡ��Ȩ��Ƶ��
    float freq1 = (float)max_idx * Fre_Sam / (float)ADCDataLength;
    float freq2 = (float)(max_idx + 1) * Fre_Sam / (float)ADCDataLength;
    float freq3 = (float)(max_idx - 1) * Fre_Sam / (float)ADCDataLength;
    
    // ����ͷ��ֵ��ƫ���С��ֵ��
    if (max_idx > 0 && max_idx < ADCDataLength/2 - 1)
    {
        float p1 = VOL[max_idx - 1];
        float p2 = VOL[max_idx];
        float p3 = VOL[max_idx + 1];
        
        // ���ڶ���抛物线插值，添加除以零检查
        float denominator = 2.0f * (2.0f * p2 - p1 - p3);
        if (fabs(denominator) > 1e-6) // 避免除以零
        {
            float delta = (p3 - p1) / denominator;
            freq = freq1 + delta * (freq2 - freq1);
        }
        else
        {
            freq = freq1;
        }
    }
    else
    {
        freq = freq1;
    }
    
    return freq;
}

/************************** �Զ������ź�Ƶ�� **************************/
void Auto_Track_Freq(void)
{
    float curr_freq = 0.0f;            
    float last_freq = 0.0f;           
    float freq_sum = 0.0f;            // Ƶ��求和，用于平滑
    uint8_t freq_count = 0;           // 频率测量次数
    Fre_Sam = MAX_FRE_SAM / 3 * 2.0f;  // ��ʼ����Ƶ�ʣ����⼫ֵ��
    uint8_t loop = 0;                   
    const uint8_t MAX_LOOP = 10;       // ��������������ʱ������，减少循环次数
    const uint8_t FREQ_SAMPLES = 5;    // 频率平滑样本数，增加样本数提高稳定性

    // ����У׼����Ƶ��
    while(1)    
    {
        loop++; 
        if(loop > MAX_LOOP) break;     // ��ʱ����

        curr_freq = Get_Signal_Freq(); // ��ȡ��ǰƵ��
        
        // 累积频率值用于平滑
        freq_sum += curr_freq;
        freq_count++;
        
        // 当收集了足够的样本后进行平滑
        if(freq_count >= FREQ_SAMPLES)
        {
            curr_freq = freq_sum / freq_count;
            freq_sum = 0.0f;
            freq_count = 0;
        }
        
        // 确保频率有效
        if(curr_freq <= 0) continue;
        
        // Ƶ���ȶ����˳�
        if(fabs(last_freq - curr_freq) < 3.0f && loop > FREQ_SAMPLES)
        {
            break;
        }   
        
        // ��̬����Ŀ������ʣ�16��/���ڣ�
        float target_sam = curr_freq * 16.0f;
        // �߽籣��
        Fre_Sam = fmin(fmax(target_sam, MIN_FRE_SAM), MAX_FRE_SAM);
        
        // ����߽����˳�
        if(Fre_Sam >= MAX_FRE_SAM || Fre_Sam <= MIN_FRE_SAM)  
        {
            curr_freq = Get_Signal_Freq();
            break;
        }
        
        last_freq = curr_freq; 
    }
    // 确保频率有效
    if(curr_freq > 0)
    {
        Fre = curr_freq;
    }
    else
    {
        Fre = 1000.0f; // 默认频率
    }
}

/************************** ����г���жϲ������� **************************/
uint8_t Judge_Wave_Type(void)
{
    float fft_max = 0;
    uint16_t max_idx = 1;
    
    // ʱ��ת������FFT
    for (uint16_t i = 0; i < ADCDataLength; i++)
    {
        fft_data[i].real = VOL[i]; 
        fft_data[i].imag = 0;
    }
    fft(ADCDataLength, fft_data);
    
    // �����ֵ����һ��
    for (uint16_t i = 0; i < ADCDataLength; i++)
    {
        fft_data[i].real = sqrt(fft_data[i].real * fft_data[i].real + fft_data[i].imag * fft_data[i].imag); 
    }
    fft_data[0].real /= ADCDataLength; 
    for (uint16_t i = 1; i < ADCDataLength / 2; i++)
    {
        fft_data[i].real = fft_data[i].real / ADCDataLength * 4.0f;
    }
    
    // �һ���Ƶ��
    for (uint16_t i = 1; i < ADCDataLength / 2; i++)
    {
        if (fft_data[i].real > fft_max)
        {
            fft_max = fft_data[i].real;
            max_idx = i;
        }
    }
    
    // ����г�������жϲ�������
    if(max_idx * 2 < ADCDataLength && fft_data[max_idx * 2].real > fft_max * 0.45f)        // 2��г����45% �� ��ݲ�
    {
        return 3;
    }
    else if(max_idx * 3 < ADCDataLength && fft_data[max_idx * 3].real > fft_max * 0.20f)   // 3��г����20% �� ����
    {
        return 2;
    }
    else if(max_idx * 3 < ADCDataLength && fft_data[max_idx * 3].real > fft_max * 0.10f)   // 3��г����10% �� ���ǲ�
    {
        return 1;
    }
    return 0; // ������г�� �� ���Ҳ�
}

/************************** �������Ʋ��� **************************/
void Apply_Moving_Average(float input[], float output[], uint16_t length, uint8_t filter_size)
{
    for (uint16_t i = 0; i < length; i++)
    {
        float sum = 0.0f;
        uint8_t count = 0;
        
        // �������ڼ���
        for (int8_t j = -filter_size/2; j <= filter_size/2; j++)
        {
            int16_t index = i + j;
            if (index >= 0 && index < length)
            {
                sum += input[index];
                count++;
            }
        }
        
        output[i] = sum / count;
    }
}

/************************** TFT��ʽ����ӡ���� **************************/
void TFT_Printf(uint16_t x, uint16_t y, uint16_t color, char *format, ...)
{
    // ��ָ��/Խ�籣��
    if (format == NULL || x >= TFT_WIDTH || y >= TFT_HEIGHT) return;

    // ��ʽ���ַ�������ȫ�棬���⻺���������
    char buf[128] = {0};                 
    va_list arg;                           
    va_start(arg, format);                
    vsnprintf(buf, sizeof(buf)-1, format, arg);  
    va_end(arg);                           

    // ������ɫ����ӡ
    LCD_SetTextColor(color);
    LCD_DisplayStringLine(y, x, (uint8_t*)buf);
}

