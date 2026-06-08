/* ****************************
 * Project description:
 *
 * A Project empty template file
 *
 * Author: 创新基地 -> 2025 刘弘涛
 *
 * Creation Date: 2025/01/09
 *
 * Update date: 2025/01/09
 * ****************************/

/* ***************************** Include & Define Part     	*****************************
 * 头文件声明及宏定义区
 * */
#include "User.h"

/* ***************************** Variable definition Part   *****************************
 * 变量定义区
 * */

// ADC采样序列
extern uint32_t ADCData[];
float Vol1[256]={0};
float Vol2[256]={0};
uint16_t INDEX=0;
uint8_t FLAG=0;				//为0画波形 为1画频谱
uint8_t stop=0;				//控制暂停
uint8_t AUto=0;				//自动调整
uint16_t buchang=1;		//控制显示步长
uint16_t disp_count=256;		// 鏄剧ず閲囨牱鐐规暟


// 菜单序号变量
uint8_t MenuSign = 0;
uint8_t show_open=0;
	
uint32_t My_Fs=256000;
static float g_spectrum_temp[ADCDataLength / 2];

static float g_hanning_window[ADCDataLength];
static uint8_t g_hanning_ready = 0;

static void Spectrum_InitHanningWindow(void)
{
	uint16_t count;
	float phase;
	
	if( g_hanning_ready != 0 )
		return;
	
	if( ADCDataLength <= 1 )
	{
		g_hanning_window[0] = 1.0f;
		g_hanning_ready = 1;
		return;
	}
	
	for( count = 0 ; count < ADCDataLength ; count ++ )
	{
		phase = 2.0f * PI * count / ADCDataLength;
		g_hanning_window[count] = 0.35875f
														- 0.48829f * (float)cos( phase )
														+ 0.14128f * (float)cos( 2.0f * phase )
														- 0.01168f * (float)cos( 3.0f * phase );
	}
	
	g_hanning_ready = 1;
}

//uint32_t IC_GetDuty(void);
//void IC_Init(void);

/* ***************************** Main Part                  *****************************
 * 主函数区
 * */
void User_main(void)
{ 
	uint16_t count = 0;
	
	// 初始化全部
	Init_All();
	
	// 显示主界面
	Disp_Main();
	
	while(1)
	{
	
		switch( MenuSign )
		{
			case 0: 
				if( Ps2KeyValue != KeyValue_Null ) 	//在未选中菜单时有按键按下
					Change_Menu( Ps2KeyValue );				//根据按键改变菜单界面
				;break;
			case 1: MenuHaddler_1(); break;
			case 2: MenuHaddler_2(); break;
			case 3: MenuHaddler_3(); break;
			case 4: MenuHaddler_4(); break;
			case 5: MenuHaddler_5(); break;
			default: break;
		}
		
		delay_ms(10);
	}
}

/* ***************************** Initialization Part        *****************************
 * 初始化函数区
 * */

// 初始化全部 参数：无
void Init_All()
{
	LCD_Clear(Black);
	
	// 初始化ADC
	User_ADC_Init( 0 );
	
//	// 初始化DAC
//	User_DAC_Init();
	
	// 初始化AD8370
	//AD8370_Init();
	
	// 初始化DAC8562
	//DAC8562_Init( 0 );
	
	// 初始化PGA2310
	PGA2310_Init();
	
	// 初始化IIC通信
	//IIC_Init();
	
	// 初始化SPI通信
	//SPI_GPIO_Init( 1 );
	
	// 初始化串口(用于控制9958和9851输出)
	Init_Uart(115200);
	// DDS结构体初始化
	DDSDataInit();
	

	// 初始化ADS1256
	//ADS1256_Init();
}

/* ***************************** Display Part               *****************************
 * 显示函数区
 * */

// 显示界面框架 参数：无
void Disp_Main()
{
	uint8_t count;
	
	// Show title
	OS_String_Show( 300 - 32 * 2 , 16 ,32 , 1 , TitleStr );
	
	// Draw line
	LCD_Appoint_Clear( 0 ,64 , 800 , 64 + 8 ,White );
	LCD_Appoint_Clear( 0 ,480 - 32 - 8 , 800 , 480 - 32 ,White );
	LCD_Appoint_Clear( 250 , 64 + 8 , 250 + 2 , 480 - 32 - 8 , White );
	//LCD_Appoint_Clear( 300 + 2 , 96 + 64 * 4 , 800 , 96 + 64 * 4 + 2 , White );
	
	// Show model version str
	OS_String_Show( 32 , 480 - 16 - 8 ,16 , 0 , ModelVerStr );
	// Show user version str
	//OS_String_Show( 632 , 480 - 16 - 8 ,16 , 0 , UserVerStr );
	
//	// Disp menu
//	for( count = 1 ; count < MenuChoiceNum + 1 ; count ++ )
//		OS_String_Show( 32 , 32 + 64 * count ,32 , 0 , "—" );
//	for( count = 0 ; count < MenuChoiceNum ; count ++ )
//	{
//		switch( count )
//		{
//			case 0: OS_String_Show( 32 , 96 ,32 , 0 , "频率：" );break;
//			case 1: OS_String_Show( 32 , 96 + 64 ,32 , 0 , "幅度：" );break;
//			case 2: OS_String_Show( 32 , 96 + 64 * 2 ,32 , 0 ,"峰峰值：" );break;
//			case 3: OS_String_Show( 32 , 96 + 64 * 3 ,32 , 0 , "最大值：" );break;
//			case 4: OS_String_Show( 32 , 96 + 64 * 4 ,32 , 0 , "最小值：" );break;
//			default: break;
//		}
//	}

			 OS_String_Show( 32 , 96 ,24 , 0 , "KEY1->示波器" );
			 OS_String_Show( 32 , 96 + 48 ,24 , 0 , "KEY2->频析仪" );
//			 OS_String_Show( 32 , 96 + 48 * 2 ,24 , 0 ,"峰峰值：" );
//			 OS_String_Show( 32 , 96 + 48 * 3 ,24 , 0 , "最大值：" );
//			 OS_String_Show( 32 , 96 + 48 * 4 ,24 , 0 , "最小值：" );
//			 OS_String_Show( 32 , 96 + 48 * 5 ,24 , 0 , "占空比：" );
}

// 显示界面框架 参数：无
void Disp_Main1()
{
	uint8_t count;
	
	// Show title
	OS_String_Show( 400 - 32 * 2 , 16 ,32 , 0 , TitleStr );
	
	// Draw line
	LCD_Appoint_Clear( 0 ,64 , 800 , 64 + 8 ,White );
	LCD_Appoint_Clear( 0 ,480 - 32 - 8 , 800 , 480 - 32 ,White );
	LCD_Appoint_Clear( 250 , 64 + 8 , 250 + 2 , 480 - 32 - 8 , White );
	LCD_Appoint_Clear( 0 ,70 , 240 , 800 ,Black );
	LCD_Appoint_Clear( 0 ,64 , 800 , 64 + 8 ,White );
	LCD_Appoint_Clear( 0 ,480 - 32 - 8 , 800 , 480 - 32 ,White );
	//LCD_Appoint_Clear( 300 + 2 , 96 + 64 * 4 , 800 , 96 + 64 * 4 + 2 , White );
	
	// Show model version str
	OS_String_Show( 32 , 480 - 16 - 8 ,16 , 0 , ModelVerStr );
	// Show user version str
	OS_String_Show( 632 , 480 - 16 - 8 ,16 , 0 , UserVerStr );
	

//			 OS_String_Show( 32 , 96 ,24 , 0 , "波形：" );
			 OS_String_Show( 32 , 96 + 48 ,24 , 0 , "频率：" );
			 OS_String_Show( 32 , 96 + 48 * 2 ,24 , 0 ,"幅度：" );
			 OS_String_Show( 32 , 96 + 48 * 3 ,24 , 0 , "波形：" );
//			 OS_String_Show( 32 , 96 + 48 * 3 ,24 , 0 , "占空比：" );
//			 OS_String_Show( 32 , 96 + 48 * 5 ,24 , 0 , "：" );
}

// 输出数值 参数：1>位置；2>数值；3>输出格式,如"数值%0.0f"
void Show_Val( uint8_t location , float value , char *str )
{
	
	if( location > 0 && location <= 10 )
		OS_Num_Show( 130 , 96 + 48 * ( location - 1 ) ,24 , 1 , value , str );
	else if( location > 10 && location <= 20 )
		OS_Num_Show( 500 + 48 , 96 + 32 * ( location - 11 ) ,24 , 1 , value , str );
	else
		OS_String_Show( 250 + 64 , 96 ,32 , 1 , "ERROR" );
	
}

// 切换菜单页 参数：1>菜单序号(1~5)
void Change_Menu( uint8_t menu_sign )
{
	uint8_t count;
	
	// 清除右边显示区域
	LCD_Appoint_Clear( 250 +2 , 64 + 8 , 800 , 480 - 32 - 8 , Black );
	//清除左边显示区域
	LCD_Appoint_Clear( 2 , 64 + 8 , 240 , 480 - 32 - 8 , Black );
	
//	for( count = 1 ; count < MenuChoiceNum + 1 ; count ++ )
//		OS_String_Show( 32 , 32 + 64 * count ,32 , 1 , "—" );
//	
//	if( menu_sign > 0 && menu_sign <= MenuChoiceNum )
//		OS_String_Show( 32 , 32 + 64 * menu_sign ,32 , 1 , "◆" );
//	else
//		menu_sign = 0;
	
//			 OS_String_Show( 32 , 96 ,24 , 0 , "频率：" );
//			 OS_String_Show( 32 , 96 + 48 ,24 , 0 , "幅度：" );
//			 OS_String_Show( 32 , 96 + 48 * 2 ,24 , 0 ,"峰峰值：" );
//			 OS_String_Show( 32 , 96 + 48 * 3 ,24 , 0 , "最大值：" );
//			 OS_String_Show( 32 , 96 + 48 * 4 ,24 , 0 , "最小值：" );
//			 OS_String_Show( 32 , 96 + 48 * 5 ,24 , 0 , "占空比：" );
Disp_Main();
	
	Ps2KeyValue = KeyValue_Null;
	MenuSign = menu_sign;
}


/* ***************************** Menu Handler Part     	 	 	*****************************
 * 菜单执行函数区
 */

// 菜单1执行函数 参数：无
void MenuHaddler_1()
{
	int i=0,Fre=0;
	float	min=4096,max=0,high=0,low=0;
	Ps2KeyValue = KeyValue_Null;

		
//	//显示数据函数
//	Show_Val(1,1,"%0.3f");
	
	
	
	while( Ps2KeyValue != KeyValue_Back )
	{
		//重置
		min=4096;		
		max=0;
		high=0;
		low=0;
		FLAG=0;
		
		// if(Ps2KeyValue==KeyValue_0&&FLAG==1)					//画波形
		// 	FLAG=0;																			
		// else	if(Ps2KeyValue==KeyValue_0&&FLAG==0)		//画频谱
		// 	FLAG=1;
		
		if(Ps2KeyValue==KeyValue_Minus&&stop==0)			//按下减号暂停
			stop=1;
		else if(Ps2KeyValue==KeyValue_Minus&&stop==1)	//按下减号恢复显示
			stop=0;
		
		if(Ps2KeyValue==KeyValue_Add&&AUto==0)			//按下加号自动
			AUto=1;
		else if(Ps2KeyValue==KeyValue_Add&&AUto==1)	//按下恢复显示
			AUto=0;
		
		Ps2KeyValue = KeyValue_Null;
		
		
		//默认关闭显示，选择哪段波形显示再到后面代码打开
		show_open=0;
		
		// 初始化采样率为256kHz 采集1K-256K的频率
		My_Fs=256000;
		ADC_TIM3_Init( My_Fs );				

		Get_ACVol(Vol1);
		INDEX=Get_FreSpectrum(Vol1);	//FFT
		Fre=My_Fs*1.0/256.0*INDEX;		//第一次粗测测得频率

			// Low-freq: 256K coarse <2KHz unreliable, redo at 10K
			if(Fre <= 2000)
			{
				My_Fs = 10000;
				ADC_TIM3_Init( My_Fs );
				Get_ACVol(Vol1);
				INDEX = Get_FreSpectrum(Vol1);
				Fre = My_Fs * 1.0 / 256.0 * INDEX;
			}
		
		
		if(AUto==0)		//非auto模式 画出细测波形
			show_open=1;

		//根据粗测调整采样率
		if(Fre<=2000)
		{
			My_Fs=10000;
			ADC_TIM3_Init( My_Fs );
		}
		else if(Fre>2000&&Fre<10000)
		{
			My_Fs=Fre*20;
			ADC_TIM3_Init( My_Fs );
		}
		 else if(Fre>10000&&Fre<60000)
		{
			My_Fs=Fre*10;
			ADC_TIM3_Init( My_Fs );	
		}
		else if(Fre>60000)
		{
			My_Fs=Fre*7;
			ADC_TIM3_Init( My_Fs );	
		}
		

			// Update disp_count for non-AUTO display (~4 cycles)
			if(AUto == 0 && Fre > 0)
			{
				disp_count = (uint16_t)(My_Fs / Fre * 4);
				if(disp_count > 250) disp_count = 250;
				if(disp_count < 40) disp_count = 40;
			}
		Get_ACVol(Vol1);
		INDEX=Get_FreSpectrum(Vol1);	//FFT
		Fre=My_Fs*1.0/256.0*INDEX;		//细测得频率

		
		//频率200以下单独设置采样
		if(Fre<200)
		{
			show_open=0;								//关闭显示
			My_Fs=512;
			ADC_TIM3_Init( My_Fs );
			
			Get_ACVol(Vol1);
			INDEX=Get_FreSpectrum(Vol1);
			Fre=My_Fs*1.0/256.0*INDEX;		
		}
	
		
		//最大最小值
		for(i=0;i<256;i++)
		{
			if(ADCData[i]<min)
				min=ADCData[i];
			else if(ADCData[i]>max)
				max=ADCData[i];
		}

		//占空比，修改之后可以注释	
		high=0;
		low=0;	
		
		for(i=0;i<256;i++)
		{
			if(ADCData[i]>max*0.8)
				high++;
			else if(ADCData[i]<min+200)
				low++;
		}
		
		max=(max/4095.0)*3.3;
		min=(min/4095.0)*3.3;
		
		
		//数据都按细测的显示
			OS_String_Show( 32 , 96 + 48*2 ,24 , 1 , "频率：" );
			OS_String_Show( 32 , 96 + 48 * 3 ,24 , 1 ,"幅度：" );
			OS_String_Show( 32 , 96 + 48 * 4 ,24 , 1 , "占空比：" );
			OS_String_Show( 32 , 96 + 48 * 5 ,24 , 1 , "最大值：" );
			OS_String_Show( 32 , 96 + 48 * 6 ,24 , 1 , "最小值：" );
		
		
		if(stop==0)		//暂停下停止更新
		{
			Show_Val(3,Fre,"%0.3f");					//频率		
			Show_Val(4,max-min,"%0.3f");			//
			//Show_Val(3,Vol1[INDEX],"%0.3f");			//可以用基波幅值，但相减更准
			Show_Val(5,(high*1.0)/((high+low)*1.0),"%0.3f");					//最大值		
			Show_Val(6,max,"%0.3f");					//最小值		
			Show_Val(7,min,"%0.3f");					//峰峰值
		 }

		
		//AUTO按键实现
		if(AUto==1)
		{
			show_open=1;				// 鎵撳紑鏄剧ず
			My_Fs=Fre*64;				// Fre*64=4鍛ㄦ湡/256閲囨牱, 涓婇檺1.4MHz
			ADC_TIM3_Init( My_Fs );
			
			buchang=1;
			if(My_Fs > 1400000) My_Fs = 1400000;
			disp_count = (uint16_t)(My_Fs / Fre * 4);
			if(disp_count > 250) disp_count = 250;
			if(disp_count < 40) disp_count = 40;
			
			Get_ACVol(Vol1);
			INDEX=Get_FreSpectrum(Vol1);
			Fre=My_Fs*1.0/256.0*INDEX;
		}
		if(AUto==0)
		{
			buchang=1;
			if(Fre > 0)
			{
				disp_count = (uint16_t)(My_Fs / Fre * 4);
				if(disp_count > 250) disp_count = 250;
				if(disp_count < 40) disp_count = 40;
			}
		}


		
		
		delay_ms(10);
	}
	Change_Menu( 0 );
}

// 菜单2执行函数 参数：无
void MenuHaddler_2()
{
	// float FREQ=0;
	// float Dutyy=0,VVOL=2.0;
	// uint8_t waVE=0;
	// Disp_Main1();
	// Ps2KeyValue = KeyValue_Null;
	// while( Ps2KeyValue != KeyValue_Back )
	// {
		
	// 	if(Ps2KeyValue==KeyValue_1)							//改变频率 按键1 
	// 	{
	// 		Ps2KeyValue = KeyValue_Null;
	// 		while(Ps2KeyValue!=KeyValue_Enter)
	// 			if(Ps2KeyValue==KeyValue_Ride)			//按下*号开始输入
	// 				FREQ=PS2_ReadNum(1000);						//读取键盘
			
	// 			dacClose();
	// 			dacInit();
	// 			setDDS(VVOL,(uint32_t)FREQ*2,50,waVE,SQUAREWAVE);
	// 			delay_ms(1);
	// 			dacOpen();
			
	// 	}
	// 	else if(Ps2KeyValue==KeyValue_2)				//改变输出幅值
	// 	{
	// 		Ps2KeyValue = KeyValue_Null;
	// 		while(Ps2KeyValue!=KeyValue_Enter)
	// 			if(Ps2KeyValue==KeyValue_Ride)
	// 				VVOL=PS2_ReadNum(1000);			
				
	// 		f4_DA_Init((uint32_t)FREQ,90,VVOL);
	// 	}
	// 	else if(Ps2KeyValue==KeyValue_3)				//改变输出波形 0：正弦波 1：三角波 2：锯齿波 3：方波
	// 	{
	// 		Ps2KeyValue = KeyValue_Null;
	// 		while(Ps2KeyValue!=KeyValue_Enter)
	// 			if(Ps2KeyValue==KeyValue_Ride)
	// 				waVE=PS2_ReadNum(1000);			
				
	// 			dacClose();
	// 			dacInit();
	// 			setDDS(VVOL,(uint32_t)FREQ*2,50,waVE,SQUAREWAVE);
	// 			delay_ms(1);
	// 			dacOpen();
	// 	}
		
	// 	Ps2KeyValue = KeyValue_Null;
		
	// 	Show_Val(2,FREQ,"%0.3f");					//频率
	// 	Show_Val(3,VVOL,"%0.3f");					//频率
	// 	if(waVE==0)
	// 		Show_Val(4,0,"正弦波");
	// 	else if(waVE==1)
	// 		Show_Val(4,0,"三角波");
	// 	else if(waVE==2)
	// 		Show_Val(4,0,"锯齿波");
	// 	else if(waVE==3)
	// 		Show_Val(4,0,"方波  ");
		
	// 	delay_ms(10);
	// }
	
	// Change_Menu( 0 );
	int i=0,Fre=0;
	float	min=4096,max=0,high=0,low=0;
	Ps2KeyValue = KeyValue_Null;

		
//	//显示数据函数
//	Show_Val(1,1,"%0.3f");
	
	
	
	while( Ps2KeyValue != KeyValue_Back )
	{
		//重置
		min=4096;		
		max=0;
		high=0;
		low=0;
		FLAG=1;
		
		// if(Ps2KeyValue==KeyValue_0&&FLAG==1)					//画波形
		// 	FLAG=0;																			
		// else	if(Ps2KeyValue==KeyValue_0&&FLAG==0)		//画频谱
		// 	FLAG=1;
		
		if(Ps2KeyValue==KeyValue_Minus&&stop==0)			//按下减号暂停
			stop=1;
		else if(Ps2KeyValue==KeyValue_Minus&&stop==1)	//按下减号恢复显示
			stop=0;
		
		if(Ps2KeyValue==KeyValue_Add&&AUto==0)			//按下加号自动
			AUto=1;
		else if(Ps2KeyValue==KeyValue_Add&&AUto==1)	//按下恢复显示
			AUto=0;
		
		Ps2KeyValue = KeyValue_Null;
		
		
		//默认关闭显示，选择哪段波形显示再到后面代码打开
		show_open=0;
		
		// 初始化采样率为256kHz 采集1K-256K的频率
		My_Fs=256000;
		ADC_TIM3_Init( My_Fs );				

		Get_ACVol(Vol1);
		INDEX=Get_FreSpectrum(Vol1);	//FFT
		Fre=My_Fs*1.0/256.0*INDEX;		//第一次粗测测得频率

			// Low-freq: 256K coarse <2KHz unreliable, redo at 10K
			if(Fre <= 2000)
			{
				My_Fs = 10000;
				ADC_TIM3_Init( My_Fs );
				Get_ACVol(Vol1);
				INDEX = Get_FreSpectrum(Vol1);
				Fre = My_Fs * 1.0 / 256.0 * INDEX;
			}
		
		
		if(AUto==0)		//非auto模式 画出细测波形
			show_open=1;

		//根据粗测调整采样率
		if(Fre<=2000)
		{
			My_Fs=10000;
			ADC_TIM3_Init( My_Fs );
		}
		else if(Fre>2000&&Fre<10000)
		{
			My_Fs=Fre*20;
			ADC_TIM3_Init( My_Fs );
		}
		 else if(Fre>10000&&Fre<60000)
		{
			My_Fs=Fre*10;
			ADC_TIM3_Init( My_Fs );	
		}
		else if(Fre>60000)
		{
			My_Fs=Fre*7;
			ADC_TIM3_Init( My_Fs );	
		}
		

			// Update disp_count for non-AUTO display (~4 cycles)
			if(AUto == 0 && Fre > 0)
			{
				disp_count = (uint16_t)(My_Fs / Fre * 4);
				if(disp_count > 250) disp_count = 250;
				if(disp_count < 40) disp_count = 40;
			}
		Get_ACVol(Vol1);
		INDEX=Get_FreSpectrum(Vol1);	//FFT
		Fre=My_Fs*1.0/256.0*INDEX;		//细测得频率

		
		//频率200以下单独设置采样
		if(Fre<200)
		{
			show_open=0;								//关闭显示
			My_Fs=512;
			ADC_TIM3_Init( My_Fs );
			
			Get_ACVol(Vol1);
			INDEX=Get_FreSpectrum(Vol1);
			Fre=My_Fs*1.0/256.0*INDEX;		
		}
	
		
		//最大最小值
		for(i=0;i<256;i++)
		{
			if(ADCData[i]<min)
				min=ADCData[i];
			else if(ADCData[i]>max)
				max=ADCData[i];
		}

		//占空比，修改之后可以注释	
		high=0;
		low=0;	
		
		for(i=0;i<256;i++)
		{
			if(ADCData[i]>max*0.8)
				high++;
			else if(ADCData[i]<min+200)
				low++;
		}
		
		max=(max/4095.0)*3.3;
		min=(min/4095.0)*3.3;
		
		
		//数据都按细测的显示
			OS_String_Show( 32 , 96 + 48*2 ,24 , 1 , "频率：" );
			OS_String_Show( 32 , 96 + 48 * 3 ,24 , 1 ,"幅度：" );
			OS_String_Show( 32 , 96 + 48 * 4 ,24 , 1 , "占空比：" );
			OS_String_Show( 32 , 96 + 48 * 5 ,24 , 1 , "最大值：" );
			OS_String_Show( 32 , 96 + 48 * 6 ,24 , 1 , "最小值：" );
		
		
		if(stop==0)		//暂停下停止更新
		{
			Show_Val(3,Fre,"%0.3f");					//频率		
			Show_Val(4,max-min,"%0.3f");			//
			//Show_Val(3,Vol1[INDEX],"%0.3f");			//可以用基波幅值，但相减更准
			Show_Val(5,(high*1.0)/((high+low)*1.0),"%0.3f");					//最大值		
			Show_Val(6,max,"%0.3f");					//最小值		
			Show_Val(7,min,"%0.3f");					//峰峰值
		 }

		
		//AUTO按键实现
		if(AUto==1)
		{
			show_open=1;				// 鎵撳紑鏄剧ず
			My_Fs=Fre*64;				// Fre*64=4鍛ㄦ湡/256閲囨牱, 涓婇檺1.4MHz
			ADC_TIM3_Init( My_Fs );
			
			buchang=1;
			if(My_Fs > 1400000) My_Fs = 1400000;
			disp_count = (uint16_t)(My_Fs / Fre * 4);
			if(disp_count > 250) disp_count = 250;
			if(disp_count < 40) disp_count = 40;
			
			Get_ACVol(Vol1);
			INDEX=Get_FreSpectrum(Vol1);
			Fre=My_Fs*1.0/256.0*INDEX;
		}
		if(AUto==0)
		{
			buchang=1;
			if(Fre > 0)
			{
				disp_count = (uint16_t)(My_Fs / Fre * 4);
				if(disp_count > 250) disp_count = 250;
				if(disp_count < 40) disp_count = 40;
			}
		}


		
		
		delay_ms(10);
	}
	Change_Menu( 0 );
}


// 菜单3执行函数 参数：无
void MenuHaddler_3()
{
//	uint32_t duty=0;
//	IC_Init();
	Ps2KeyValue = KeyValue_Null;
	while( Ps2KeyValue != KeyValue_Back )
	{
//		duty=IC_GetDuty();
//		Show_Val(2,duty,"%0.3f");					//频率
		
		delay_ms(10);
	}
	
	Change_Menu( 0 );
}

// 菜单4执行函数 参数：无
void MenuHaddler_4()
{
	Ps2KeyValue = KeyValue_Null;
	while( Ps2KeyValue != KeyValue_Back )
	{
		
	}
	
	Change_Menu( 0 );
}

// 菜单5执行函数 参数：无
void MenuHaddler_5()
{
	Ps2KeyValue = KeyValue_Null;
	while( Ps2KeyValue != KeyValue_Back )
	{
		
	}
	
	Change_Menu( 0 );
}

/* ***************************** Custom Function Part       *****************************
 * 其他自定义函数区
 */

// 获取信号幅频相频 参数：1>采样电压数据(返回幅频数据)；2>返回相频数据； 返回：1>基波频点下标
uint16_t Get_FreSpectrum( float vol_data[ADCDataLength])//
{
	uint16_t count , index = 0;		// 计数器；基波频点下标
	complex data[ADCDataLength];	// 复数数据组
	float vpp_max = 0;						// 最大幅值
	float mean_value = 0.0f;
	float noise_floor = 0.0f;
	
	Spectrum_InitHanningWindow();
	
	for( count = 0 ; count < ADCDataLength ; count ++ )
		mean_value += vol_data[count];
	mean_value /= ADCDataLength;
	
	// 频谱分析前乘强旁瓣抑制窗，进一步减小低频方波等信号的频谱泄露
	for( count = 0 ; count < ADCDataLength ; count ++ )	
	{
		data[count].real = ( vol_data[count] - mean_value ) * g_hanning_window[count];	// 实部为电压值
		data[count].imag = 0;								// 虚部为0
	}
	
	// 对数据做FFT
	fft( ADCDataLength , data );												
	
	// 对前半数据取模以及求出相角
	for( count = 0 ; count < ADCDataLength / 2 ; count ++ )	
	{
		vol_data[count] = sqrt(data[count].real * data[count].real + data[count].imag * data[count].imag);//模值计算
//		pha_data[count] = atan2( data[count].imag , data[count].real ) * 180 / PI;//实部和虚部转换成相角
	}
	
	// 提取直流量
	vol_data[0] = vol_data[0] / ADCDataLength;	// 第一个数据除以采样点数为直流分量
	
	// 提取谐波分量
	for( count = 1 ; count < ADCDataLength / 2 ; count ++ )
		vol_data[count] = vol_data[count] / ADCDataLength * 4;	// 对应频点模值除以采样点数乘以4得到幅值
	
	// 两遍加权平滑频谱，进一步抑制离散小凸起
	g_spectrum_temp[0] = vol_data[0];
	g_spectrum_temp[1] = vol_data[1];
	for( count = 2 ; count < ADCDataLength / 2 - 2 ; count ++ )
		g_spectrum_temp[count] = ( vol_data[count - 2] + 2.0f * vol_data[count - 1] + 4.0f * vol_data[count] + 2.0f * vol_data[count + 1] + vol_data[count + 2] ) * 0.1f;
	g_spectrum_temp[ADCDataLength / 2 - 2] = vol_data[ADCDataLength / 2 - 2];
	g_spectrum_temp[ADCDataLength / 2 - 1] = vol_data[ADCDataLength / 2 - 1];
	
	for( count = 0 ; count < ADCDataLength / 2 ; count ++ )
		vol_data[count] = g_spectrum_temp[count];
	
	g_spectrum_temp[0] = vol_data[0];
	g_spectrum_temp[1] = vol_data[1];
	for( count = 2 ; count < ADCDataLength / 2 - 2 ; count ++ )
		g_spectrum_temp[count] = ( vol_data[count - 2] + 2.0f * vol_data[count - 1] + 4.0f * vol_data[count] + 2.0f * vol_data[count + 1] + vol_data[count + 2] ) * 0.1f;
	g_spectrum_temp[ADCDataLength / 2 - 2] = vol_data[ADCDataLength / 2 - 2];
	g_spectrum_temp[ADCDataLength / 2 - 1] = vol_data[ADCDataLength / 2 - 1];
	
	for( count = 0 ; count < ADCDataLength / 2 ; count ++ )
		vol_data[count] = g_spectrum_temp[count];
	
	// 寻找基波频点(除直流外幅值最大的频率点)		保留最大值和索引
	for( count = 1 ; count < ADCDataLength / 2 ; count ++ )
	{
		if( vol_data[count] > vpp_max )
		{
			vpp_max = vol_data[count];
			index = count;
		}
	}
	
	noise_floor = vpp_max * 0.06f;
	for( count = 1 ; count < ADCDataLength / 2 ; count ++ )
	{
		if( vol_data[count] < noise_floor )
			vol_data[count] = 0.0f;
	}
	
	return index;
}

//从1256读电压函数 参数：1>通道1；2>通道2；3>模式(0为单通道测量，1为两通道差分测量) 返回：电压值( -5v 至 +5v )
float ADS1256_ReadVol( uint8_t ch_1 , uint8_t ch_2 , uint8_t mode ) 
{
	float adc_data;
	float vol;
	float base_vol = 4.9896;;
	
	if( ch_1 < 8 )
		ch_1 = ch_1 * 16;
	else 
		ch_1 = 0;
	
	if( mode == 0 )
		ch_2 = ADS1256_MUXN_AINCOM;
	
	adc_data = ADS1256ReadData( ch_1 | ch_2 );
	
	adc_data = adc_data > 0x7fffff ? adc_data - 0xffffff : adc_data;
	
	vol = (float)adc_data / 0x7fffff * base_vol;//采集数据比上4096乘以基准电压
	
	return vol;
}

//从PS2输入数字 参数：1>未按键时返回的数值 返回：键入的数值
float PS2_ReadNum( float num )
{
	uint8_t count = 0;
	uint8_t dec_sign = 0;
	float temp_num = 0;
	
	if( Ps2KeyValue <= KeyValue_9 ||Ps2KeyValue==KeyValue_Ride)
	{
		Ps2KeyValue=KeyValue_0;
		TIM_Cmd( TIM6 , DISABLE );
		
		LCD_Appoint_Clear( 32 , 96 + 64 * 4 , 250 + 1 , 480 - 32 - 8 , Black );
		OS_Rect_Draw( 32 , 96 + 64 * 4 , 250 , 96 + 64 * 5 , 1 , White );
		
		while( Ps2KeyValue <= KeyValue_Point && count < 8 )//键值小于10，并且count小于三
		{
			if( dec_sign == 0 )
			{
				if( Ps2KeyValue == KeyValue_Point )
				{
					dec_sign = 1;
					count = 0;
				}
				else
					temp_num = temp_num * 10 + Ps2KeyValue;
			}
			else
				temp_num = temp_num + (float)Ps2KeyValue / pow( 10 , count );
			
			OS_Num_Show( 32 + 16 , 96 + 64 * 4 + 16 , 32 , 1 ,temp_num , "-> %0.2f" );
			
			count ++;
			Ps2KeyValue = KeyValue_Null;
			while( Ps2KeyValue == KeyValue_Null );
		}
		
		Ps2KeyValue = KeyValue_Null;
		LCD_Appoint_Clear( 32 , 96 + 64 * 4 , 250 + 1 , 480 - 32 - 8 , Black );
	}
//	else
//		temp_num = num;
	
	Ps2KeyValue = KeyValue_Null;
	
	return temp_num;
}


//void IC_Init(void)
//{	
//	//配置输出PWM的GPIO
//	GPIO_InitTypeDef GPIO_InitStructure;
//		//配置时基单元
//	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
//		//配置输入捕获的通道
//	TIM_ICInitTypeDef TIM_ICInitStructure;
//	
//	//配置时钟
//	RCC_APB1PeriphClockCmd(RCC_APB2Periph_TIM1,ENABLE);//使用APB1开启时钟函数，因为TIM2是APB1总线的外设,这里使用的是内部时钟，不需要初始化GPIO口
//	RCC_APB2PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
//	

//	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF;
//	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_8;
//	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
//	GPIO_Init(GPIOA,&GPIO_InitStructure);
//	//选择时基单元的时钟
//	TIM_InternalClockConfig(TIM1);

//	TIM_TimeBaseInitStructure.TIM_ClockDivision=TIM_CKD_DIV1;//时钟分频
//	TIM_TimeBaseInitStructure.TIM_CounterMode=TIM_CounterMode_Up;//计数器模式，向上计数
//	TIM_TimeBaseInitStructure.TIM_Period=65535-1;//ARR，要实现调节不同的频率可以改变ARR和PSC但是改变ARR的话也会改变占空比，所以这里只调节PSC，当ARR的值为100时CCR的值直接就是占空比
//	TIM_TimeBaseInitStructure.TIM_Prescaler=72-1;//预分频器的值、PSC
//	TIM_TimeBaseInitStructure.TIM_RepetitionCounter=0;//重复计数器的值，高级计数器才用
//	TIM_TimeBaseInit(TIM1,&TIM_TimeBaseInitStructure);//初始化时基单元
//	

//	TIM_ICInitStructure.TIM_Channel=TIM_Channel_1;//通道1
//	TIM_ICInitStructure.TIM_ICFilter=0x0;//滤波
//	TIM_ICInitStructure.TIM_ICPolarity=TIM_ICPolarity_Rising;//上升沿
//	TIM_ICInitStructure.TIM_ICPrescaler=TIM_ICPSC_DIV1;//分频
//	TIM_ICInitStructure.TIM_ICSelection=TIM_ICSelection_DirectTI;//不用缓冲寄存器
////	TIM_ICInit(TIM3,&TIM_ICInitStructure);
////	//初始化两个输入捕获通道
////	TIM_ICInitStructure.TIM_Channel=TIM_Channel_2;//通道2
////	TIM_ICInitStructure.TIM_ICFilter=0xF;//滤波
////	TIM_ICInitStructure.TIM_ICPolarity=TIM_ICPolarity_Falling;//上升沿
////	TIM_ICInitStructure.TIM_ICPrescaler=TIM_ICPSC_DIV1;//分频
////	TIM_ICInitStructure.TIM_ICSelection=TIM_ICSelection_IndirectTI;//不用缓冲寄存器
////	TIM_ICInit(TIM3,&TIM_ICInitStructure);

//	TIM_PWMIConfig(TIM1,&TIM_ICInitStructure);//效果等同于配置上面的两个通道，这个函数自动把另一个配置成相反的参数
//	
//	//配置主从模式
//	TIM_SelectInputTrigger(TIM1,TIM_TS_TI1FP1);//配置触发源
//	TIM_SelectSlaveMode(TIM1,TIM_SlaveMode_Reset);//配置从模式
//	
//	TIM_Cmd(TIM1,ENABLE);//启动定时器,启动之后cnt就会在内部时钟驱动下不断自增，当从模式信号来时清零
//	
//}

////获取占空比函数，高电平计数值在CCR2中整个周期计数值在CCR1中
//uint32_t IC_GetDuty(void)
//{//两个通道同时捕获，上升沿到下降沿为高电平时间，上升沿到上升沿为一个周期时间
//	return (TIM_GetCapture2(TIM1)+1)*100/(TIM_GetCapture1(TIM1)+1);//显示整数
//}


/* ***************************** IRQHandler Part    	     	*****************************
 * 中断执行函数区
 */


/* ***************************** 						END 	   	     	*****************************/


