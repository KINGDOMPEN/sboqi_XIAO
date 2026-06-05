/*
*********************************************************************************************************
                                               _04_OS
    File			 : Drive_DAC.c
    By  			 :
    platform   : STM32F407ZG
	Data   		 : 2018/7/16
    function 	 : DAC配置程序
*********************************************************************************************************
*/
#include "Drive_DAC.h"


/* 私有宏定义 ----------------------------------------------------------------*/
#define DAC_ADDRESS 0x40007414
/* 私有（静态）函数声明 ------------------------------------------------------*/
const uint16_t aSine12bit[4] = {2772,3796,1323,299};
/* 全局变量定义 --------------------------------------------------------------*/
ddsStruct ddsStructData;
/* 全局函数编写 --------------------------------------------------------------*/

u16 changdu;
u32 sinF=1000,sinD=50,sinV=2.0,sinx=0;//sinX是改变相位差的参数

/**
    @brief  生成sin表
    @param  无
    @retval 无
*/
static double ddsSinWave(uint32_t t, uint32_t T,double cycle)
{
	t %= T;
	return sin(2 * 3.14159265358979 * t / T);
}

static double ddsTriangleWave(uint32_t t,uint32_t T,double cycle)
{
	t %= T;
	if(t < (T/4) )
		return 4.0f * t /T ;
	else if(t < (T*3/4))
		return 2.0f - 4.0f * t /T;
	else
		return 4.0f * t/T - 4.0f;
}

static double ddsSawtoothWave(uint32_t t,uint32_t T,double cycle)
{
	t %= T;
	if(t <(T /2))
		return 2.0 * t/T;
	else
		return 2.0f * t /T - 2.0f;
}

static double ddsSquareWave(uint32_t t,uint32_t T,double cycle)
{
	t %= T;
	if(t < (T*(cycle/100.0f)) )
		return 1.0f;
	else
		return -1.0f;
}

/**
    @brief  dds结构体初始化
    @param  无
    @retval 无
*/
static void ddsDataInit(void)
{
	uint16_t i;
	for(i=0 ; i<1000 ; i++)
		ddsStructData.data[i] = 0;
	ddsStructData.wave1 = SINWAVE;
	ddsStructData.wave2 = SQUAREWAVE;
	ddsStructData.hz = 1000;
	ddsStructData.vpp = 2.0;
	ddsStructData.dutycycle = 50;
	ddsStructData.createWaveData = ddsSinWave;
	// setDDS(2,1000,50,SINWAVE);
}

/**
    @brief   dacDMA 初始化
    @param  无
    @retval 无
*/
void dacInit(void)
{
	static uint8_t firstInitFlag = False;
	GPIO_InitTypeDef GPIO_InitStruct;
	DMA_InitTypeDef  DMA_InitStruct;
	DAC_InitTypeDef  DAC_InitStruct;
	//使能相应时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA|RCC_AHB1Periph_DMA1,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC,ENABLE);
	//配置IO口
	GPIO_InitStruct.GPIO_Mode   =  GPIO_Mode_AN;
	GPIO_InitStruct.GPIO_PuPd   =  GPIO_PuPd_UP;
	GPIO_InitStruct.GPIO_Pin    =  GPIO_Pin_4|GPIO_Pin_5;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	//配置DAC1
	DAC_InitStruct.DAC_LFSRUnmask_TriangleAmplitude   = DAC_LFSRUnmask_Bit0;
	DAC_InitStruct.DAC_OutputBuffer   = DAC_OutputBuffer_Disable;
	DAC_InitStruct.DAC_Trigger     =  DAC_Trigger_T6_TRGO;
	DAC_InitStruct.DAC_WaveGeneration    = DAC_WaveGeneration_None;
	DAC_Init(DAC_Channel_1,&DAC_InitStruct);
	DAC_Cmd(DAC_Channel_1,ENABLE);
	DAC_DMACmd(DAC_Channel_1,ENABLE);	
	
	DAC_InitStruct.DAC_Trigger     =  DAC_Trigger_T2_TRGO;
	DAC_Init(DAC_Channel_2,&DAC_InitStruct);
	DAC_Cmd(DAC_Channel_2,ENABLE);
	DAC_DMACmd(DAC_Channel_2,ENABLE);	

	
	DMA_DeInit(DMA1_Stream5);//数据流5恢复缺省配置
	DMA_DeInit(DMA1_Stream6);
	
	DMA_InitStruct.DMA_Mode                  = DMA_Mode_Circular;   //循环模式
	DMA_InitStruct.DMA_Channel               = DMA_Channel_7;
	DMA_InitStruct.DMA_BufferSize            = ddsStructData.length;
	DMA_InitStruct.DMA_DIR                   = DMA_DIR_MemoryToPeripheral;
	DMA_InitStruct.DMA_FIFOMode              = DMA_FIFOMode_Disable;   //禁止FIFO
	DMA_InitStruct.DMA_FIFOThreshold         = DMA_FIFOThreshold_1QuarterFull;
	DMA_InitStruct.DMA_PeripheralBurst       = DMA_PeripheralBurst_Single;
	DMA_InitStruct.DMA_MemoryBurst           = DMA_MemoryBurst_Single;
	DMA_InitStruct.DMA_PeripheralDataSize    = DMA_PeripheralDataSize_HalfWord;
	DMA_InitStruct.DMA_MemoryDataSize        = DMA_MemoryDataSize_HalfWord;
	DMA_InitStruct.DMA_PeripheralInc         = DMA_PeripheralInc_Disable;
	DMA_InitStruct.DMA_MemoryInc             = DMA_MemoryInc_Enable;
	DMA_InitStruct.DMA_Priority              = DMA_Priority_High;
	
	DMA_InitStruct.DMA_PeripheralBaseAddr    = (u32)&(DAC->DHR12R1);//外设地址
	DMA_InitStruct.DMA_Memory0BaseAddr       = (u32)ddsStructData.data;//内存地址
	DMA_Init(DMA1_Stream5,&DMA_InitStruct);
	DMA_Cmd(DMA1_Stream5,ENABLE);
	
	DMA_InitStruct.DMA_PeripheralBaseAddr    = (u32)&(DAC->DHR12R2);//外设地址
	DMA_InitStruct.DMA_Memory0BaseAddr       = (u32)ddsStructData.data2;//内存地址
	DMA_Init(DMA1_Stream6,&DMA_InitStruct);
	DMA_Cmd(DMA1_Stream6,ENABLE);

	
	DAC_SoftwareTriggerCmd(DAC_Channel_1,ENABLE);
	DAC_SoftwareTriggerCmd(DAC_Channel_2,ENABLE);
	
	if(firstInitFlag == False)
	{
		ddsDataInit();
		firstInitFlag = True;
	}
}


/**
    @brief   关闭dac输出
    @param  无
    @retval 无
*/
void dacClose(void)
{
	DAC_Cmd(DAC_Channel_1,DISABLE);
	TIM_Cmd(TIM6,DISABLE);
	DAC_Cmd(DAC_Channel_2,DISABLE);
	TIM_Cmd(TIM2,DISABLE);
}


/**
    @brief   关闭dac输出
    @param  无
    @retval 无
*/
void dacOpen(void)
{
	DAC_Cmd(DAC_Channel_1,ENABLE);
	TIM_Cmd(TIM6,ENABLE);
	DAC_Cmd(DAC_Channel_2,ENABLE);
	TIM_Cmd(TIM2,ENABLE);
}



/**
    @brief  改变dds输出
    @param  无
    @retval 无
*/

void setDDS(double vpp,uint32_t fre,double dutyCycle,waveEnum wave1,waveEnum wave2)
{
	uint16_t i;
	float temp;
	static uint16_t preLength = 0;
	TIM_Cmd(TIM6,DISABLE);
	for(i=0 ; i<1000 ; i++)
		ddsStructData.data[i] = 0;
	if(fre < 500)
		ddsStructData.length = 512;
	else if(fre < 5000)
		ddsStructData.length = 128;
	else if(fre < 50000)
		ddsStructData.length = 64;
	else if(fre < 100000)
		ddsStructData.length  = 32;
	else if(fre < 200000)
		ddsStructData.length  = 32;
	else if(fre >= 200000)
		ddsStructData.length  = 32;
	else
		ddsStructData.length  = 512;
	changdu=(ddsStructData.length*1.0)/(360.0/(sinx*1.0));
	if(preLength != ddsStructData.length)
	{
		preLength = ddsStructData.length;
		dacInit();
	}
	
//	if(wave2 == SINWAVE)
//		ddsStructData.createWaveData = ddsSinWave;
//	else if(wave2 == TRIANGLEWAE)
//		ddsStructData.createWaveData = ddsTriangleWave;
//	else if(wave2 == SAWTOOTHWAVE)
//		ddsStructData.createWaveData = ddsSawtoothWave;
//	else if(wave2 == SQUAREWAVE)
//		ddsStructData.createWaveData = ddsSquareWave;
//	ddsStructData.wave2 = wave2;

//	for(i=0 ; i<ddsStructData.length ; i++)
//	{
//		temp = ((ddsStructData.createWaveData(i,ddsStructData.length,ddsStructData.dutycycle) + 1.0f)/2.0f);
//		ddsStructData.data[i] =  (uint16_t)(temp * (ddsStructData.vpp/3.3f) * 4095.0f);
//		
//		if(i+changdu<ddsStructData.length)
//		ddsStructData.data2[i+changdu] =  (uint16_t)(temp * (ddsStructData.vpp/3.3f) * 4095.0f);
//		else
//		ddsStructData.data2[i+changdu-ddsStructData.length] =  (uint16_t)(temp * (ddsStructData.vpp/3.3f) * 4095.0f);
//	}
	
	
	if(wave1 == SINWAVE)
		ddsStructData.createWaveData = ddsSinWave;
	else if(wave1 == TRIANGLEWAE)
		ddsStructData.createWaveData = ddsTriangleWave;
	else if(wave1 == SAWTOOTHWAVE)
		ddsStructData.createWaveData = ddsSawtoothWave;
	else if(wave1 == SQUAREWAVE)
		ddsStructData.createWaveData = ddsSquareWave;
	ddsStructData.wave1 = wave1;
	ddsStructData.vpp = vpp;
	ddsStructData.hz = fre /= 2.0;
	ddsStructData.dutycycle = dutyCycle;
	for(i=0 ; i<ddsStructData.length ; i++)
	{
		temp = ((ddsStructData.createWaveData(i,ddsStructData.length,ddsStructData.dutycycle) + 1.0f)/2.0f);
		ddsStructData.data[i] =  (uint16_t)(temp * (ddsStructData.vpp/3.3f) * 4095.0f);
		
		if(i+changdu<ddsStructData.length)
		ddsStructData.data2[i+changdu] =  (uint16_t)(temp * (ddsStructData.vpp/3.3f) * 4095.0f);
		else
		ddsStructData.data2[i+changdu-ddsStructData.length] =  (uint16_t)(temp * (ddsStructData.vpp/3.3f) * 4095.0f);
	}
	
	
	
	
	
	timer6Init(ddsStructData.hz * ddsStructData.length);
	ddsStructData.hz *= 2;
	
	
	
	TIM_Cmd(TIM6,ENABLE);
	TIM_Cmd(TIM2,ENABLE);
}

/**
    @brief  用于触发DAC输出
    @param  无
    @retval 无
*/
void timer6Init(uint32_t hz)
{
	uint32_t period = 84000000/hz;
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6,ENABLE);
	
	TIM_TimeBaseInitStruct.TIM_Period = period + 1;
	TIM_TimeBaseInitStruct.TIM_Prescaler = 0;
	TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInit(TIM6,&TIM_TimeBaseInitStruct);
	
	TIM_SelectOutputTrigger(TIM6,TIM_TRGOSource_Update);
	
	TIM_Cmd(TIM6,ENABLE);
		RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
	
	TIM_TimeBaseInitStruct.TIM_Period = period + 1;
	TIM_TimeBaseInitStruct.TIM_Prescaler = 0;
	TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseInitStruct);
	
	TIM_SelectOutputTrigger(TIM2,TIM_TRGOSource_Update);
	
	TIM_Cmd(TIM2,ENABLE);
}


/** ----------------------------------------------------------------------------
    @FunctionName  : DAC1_Init()
    @Description   : None
    @Data          : 2016/7/11
    @Explain       : None
    ------------------------------------------------------------------------------*/
void DAC1_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	DAC_InitTypeDef DAC_InitType;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);//①使能 PA 时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);//②使能 DAC 时钟
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;//模拟输入
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;//下拉
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);//①初始化 GPIO
	
	DAC_InitType.DAC_Trigger=DAC_Trigger_None; //不使用触发功能 TEN1=0
	DAC_InitType.DAC_WaveGeneration=DAC_WaveGeneration_None;//不使用波形发生
	DAC_InitType.DAC_LFSRUnmask_TriangleAmplitude=DAC_LFSRUnmask_Bit0; //屏蔽、幅值设置
	DAC_InitType.DAC_OutputBuffer=DAC_OutputBuffer_Disable ;//输出缓存关闭
	DAC_Init(DAC_Channel_1,&DAC_InitType); //③初始化 DAC 通道 1
	
	DAC_Cmd(DAC_Channel_1, ENABLE); //④使能 DAC 通道 1
	
	DAC_SetChannel1Data(DAC_Align_12b_R, 0);  //⑤12 位右对齐数据格式
}




/** ----------------------------------------------------------------------------
    @FunctionName  : Get_ADC_Average()
    @Description   : None
    @Data          : 2016/7/11
    @Explain       :
    -------------------------------------------------------------------------------
    设置通道 1(PA4) 输出电压
    vol 0~3.3V
    ------------------------------------------------------------------------------*/
void DAC1_Vol_Set(u16 vol)
{
//	double temp = vol*4096/3.3;
	DAC_SetChannel1Data(DAC_Align_12b_R,vol);//12 位右对齐数据格式
}



/*******************************(C) COPYRIGHT 2016 Wind（谢玉伸）*********************************/


//初始化之后 片上DA直接输出两路信号，峰值和频率调节setDDS函数
void f4_DA_Init(uint32_t fre,uint8_t phase,float VPP)//参数设置频率和相位差
{
	fre*=2;
	sinx=phase;
	dacClose();
  dacInit();
	setDDS(VPP,fre,50,SINWAVE,SQUAREWAVE);//定时器6初始化的函数中包含有定时器2的初始化
	delay_ms(1);
	dacOpen();
}





