/**
 * @file     main.c
 * @version  V3.00
 * $Revision: 3 $
 * $Date: 15/05/22 2:51p $
 * @brief    Show the usage of GPIO interrupt function.
 *
 * @note
 * Copyright (C) 2013 Nuvoton Technology Corp. All rights reserved.
 ******************************************************************************/
#include <stdio.h>
#include "M051Series.h"
#include "string.h"
#include "PtsPta_Value.h"
#include "PtsPta_Global.h"
#include "PtsPta_TypeDef.h"
#include "PtsPta_Init.h"
#include "PtsPta_InputOutput.h"
#include "PtsPta_NVRAM.h"
#include "PtsPta_FMC.h"
#include "PtsPta_Motor.h"
#include "PtsPta_ADC.h"
#include "pid.h"
#include "MotorLog.h"
#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#define PLL_CLOCK 50000000
#if defined(__GNUC__)
#define RXBUFSIZE 128
#else
#define RXBUFSIZE 1024
#endif
extern void default_init(void);
extern void motor_algorithm(void);

extern void detect_enter_boot_speed(uint16_t rpm, uint16_t current);
uint8_t g_u8RecData[RXBUFSIZE] = {0};
volatile uint32_t t = 0;
extern volatile uint32_t t2;

volatile uint8_t g_FoolProof = 0; // 防呆旗標
/*---------------------------------------------------------------------------------------------------------*/
/* Global variables                                                                                        */
/*---------------------------------------------------------------------------------------------------------*/

void SYS_Init(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	/* Init System Clock                                                                                       */
	/*---------------------------------------------------------------------------------------------------------*/
	/* Enable Internal RC 22.1184MHz clock */
	CLK_EnableXtalRC(CLK_PWRCON_OSC22M_EN_Msk);

	/* Waiting for Internal RC clock ready */
	CLK_WaitClockReady(CLK_CLKSTATUS_OSC22M_STB_Msk);

	/* Switch HCLK clock source to Internal RC and HCLK source divide 1 */
	CLK_SetHCLK(CLK_CLKSEL0_HCLK_S_HIRC, CLK_CLKDIV_HCLK(1));

	/* Enable external XTAL 12MHz clock */
	//  CLK_EnableXtalRC(CLK_PWRCON_XTL12M_EN_Msk);

	/* Waiting for external XTAL clock ready */
	//   CLK_WaitClockReady(CLK_CLKSTATUS_XTL12M_STB_Msk);

	/* Set core clock as PLL_CLOCK from PLL */
	CLK_SetCoreClock(PLL_CLOCK);

	/* Waiting for clock ready */
	CLK_WaitClockReady(CLK_CLKSTATUS_PLL_STB_Msk | CLK_CLKSTATUS_OSC22M_STB_Msk);

	/*---------------------------------------------------------------------------------------------------------*/
	/* Init I/O Multi-function                                                                                 */
	/*---------------------------------------------------------------------------------------------------------*/
}

/*---------------------------------------------------------------------------------------------------------*/
/* MAIN function                                                                                           */
/*---------------------------------------------------------------------------------------------------------*/
/*
Code Base On : M051BSPv3.01.001

#if ( MotorType == Motor_PTM100 )

#elif( MotorType == Motor_TBK )

#endif
//TX pin
#if 1
	if(P31 == 1)		P31 =0;	else			P31=1;
#endif

//RX pin
#if 1
	if(P30 == 1)		P30 =0;	else			P30=1;
#endif



ADC:50		Current:0.26A
ADC:73		Current:0.38A
ADC:100		Current:0.50A
ADC:125		Current:0.62A
ADC:150		Current:0.74A
ADC:177		Current:0.85A
ADC:205		Current:0.98A
ADC:235		Current:1.15A
ADC:244		Current:1.18A



POLES2_SLOTS6,
ScrewType=_PTA,
IDByPass=FALSE,
ClutchBrakeWithBuzzer=TRUE,
MODEL=PTA_B120




*/

////////////////////////////////


extern int count_3;
extern int count_4;
volatile uint32_t g_u32comRbytes = 0;
volatile uint32_t g_u32comRhead = 0;
volatile uint32_t g_u32comRtail = 0;
volatile int32_t g_bWait = TRUE;
void InitSystem(void)
{
	// ... 其他初始化 ...

	// 開機時檢查按鈕是否被壓著
	if (StartButton == 1)
	{
		g_FoolProof = 1; // 進入防呆狀態
	}
}
uint8_t copy_StartButton = 1;
extern unsigned char T_1ms, T_1ms222;
extern uint8_t getextra20data_flag;
extern void OverCurrent_Handler(void);
extern unsigned char S_10ms;

/*-------------------------------------------
  範例：P1.3 在 ADC 和 GPIO 間切換
  - ADC 模式：AIN3
  - GPIO 模式：控制馬達或輸出測試
-------------------------------------------*/
void Switch_P13_To_ADC(void);
void Switch_P13_To_GPIO(void);
void Switch_P13_To_ADC(void)
{

	/* 設定 P1.0,1,2,3,4,6 為 ADC 輸入模式 */
	SYS->P1_MFP &= ~(SYS_MFP_P10_Msk | SYS_MFP_P11_Msk | SYS_MFP_P12_Msk |
					 SYS_MFP_P13_Msk | SYS_MFP_P14_Msk | SYS_MFP_P16_Msk);

	SYS->P1_MFP |= (SYS_MFP_P10_AIN0 | SYS_MFP_P11_AIN1 | SYS_MFP_P12_AIN2 |
					SYS_MFP_P13_AIN3 | SYS_MFP_P14_AIN4 | SYS_MFP_P16_AIN6);

	/* 啟用 ADC 模組 */
	CLK_EnableModuleClock(ADC_MODULE);
	ADC_Open(ADC, ADC_ADCR_DIFFEN_SINGLE_END, ADC_ADCR_ADMD_SINGLE,
			 BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT6);
	ADC_POWER_ON(ADC);

	// printf("[Mode] Switch to ADC input mode.\n");
}

void Switch_P13_To_GPIO(void)
{
	/* 關閉 ADC 功能（避免輸出衝突） */
	ADC_POWER_DOWN(ADC);
	CLK_DisableModuleClock(ADC_MODULE);

	/* 取消多功能設定，改為 GPIO 模式 */
	SYS->P1_MFP &= ~(SYS_MFP_P10_Msk | SYS_MFP_P11_Msk | SYS_MFP_P12_Msk |
					 SYS_MFP_P13_Msk | SYS_MFP_P14_Msk | SYS_MFP_P16_Msk);

	/* 設為輸出模式 */
	GPIO_SetMode(P1, BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT6, GPIO_PMD_OUTPUT);

	/* 測試輸出控制，例如放電 */
	P16 = 0; // 可設定放電通道
	CLK_SysTickDelay(100000);

	// printf("[Mode] Switch to GPIO output mode.\n");
}

extern uint8_t stall_flag;
extern volatile uint8_t g_clutch_done_event;
extern volatile uint8_t stall_LED_flag;
volatile uint8_t pwm_enable_flag = 0;
extern uint16_t ms200_count;
extern uint16_t pwm2210_200ms_5_40_56unit;
extern uint32_t tim2_g_u32Tick ;
 uint8_t ledState = 0;
uint32_t previousTick = 0;
extern void TIMER2_Init_1ms(void);
extern uint32_t varcount;
uint16_t aaa_ccw_even[200] = {0};
uint8_t jstall_flag=0;
extern uint8_t enter_TMR1_IRQHandler_flag;
int main(void)
{

	int i;
	int set_flag = 0;

	uint8_t u8InChar = 0xff;
	static unsigned char S_DownKey, S_UPKey;
	unsigned int L_Ver;
	int stable_count = 0;
	unsigned int  prev = 0, curr;

	/* Unlock protected registers */
	SYS_UnlockReg();
	//
	/* Init System, peripheral clock and multi-function I/O */
	SYS_Init();

	/* Lock protected registers */
	SYS_LockReg();

	Variable_Init();

	GPIO_Init();

	/* Init UART0 for printf */
	UART0_Init();

	PWM_Init();
	I2C_Init();
	ADC_Init();

	L_Ver = FWVer;
	printf("\r\nreset start\r\n");
	printf("\n\nCPU  %d Hz\n", SystemCoreClock);
	printf("*****************\n");

#ifdef Scott_Debug
	printf("** PTA-Lx300 Scott_Debug ");
#else

#if (ScrewType == _PTA_Lx300)
	printf("** PTA-L300S2_SA282 V1.10 ");
#endif

#endif

#if (POLES2_SLOTS6)
	printf("Poles 2__");
#elif (POLES4_SLOTS6)
	printf("Poles 4__ ");
#endif

#if (C_POLES == Poles_UVW)
	printf("UVW\n");
#elif (C_POLES == Poles_UWV)
	printf("UWV\n");
#elif (C_POLES == Poles_VUW)
	printf("VUW\n");
#elif (C_POLES == Poles_WUV)
	printf("WUV\n");
#elif (C_POLES == Poles_VWU)
	printf("VWU\n");
#elif (C_POLES == Poles_WVU)
	printf("WVU\n");
#endif

#if (IDByPass == TRUE)
	printf("** ID:No, ");
#else
	printf("** ID:Yes,");
#endif

#if (ClutchBrakeWithBuzzer == TRUE)
	printf(" Buzzer:Yes\n");
#else
	printf(" Buzzer: No\n");
#endif

	/*if (L_Ver % 100 < 10)
		printf("** F/W = V%d.0%d \n", L_Ver / 100, L_Ver % 100); // jacob
	else
		printf("** F/W = V%d.%d \n", L_Ver / 100, L_Ver % 100);
*/
	printf("** Max Duty = %d%% \n", (PWMMaxCMR * 100) / (PWMA->CNR0));

	printf("** SVN = %s   \n", SVN);
	printf("*****************\n");

	printf("1/4 = %d, %d\n", gu32FastRpmQuarter, gu32SlowRpmQuarter);

	//GetADCValue();
 Delayms(10);   

for(i = 0; i < 20; i++)
{
    GetADCValue();
}

while(stable_count < 5)
{
	 GetADCValue();
    curr = G_StartInAdc;

    if(abs(curr - prev) < 5)
        stable_count++;
    else
        stable_count = 0;

    prev = curr;
	}	
#if (IDByPass == TRUE)
//	G_ID_Status = _OK;
//	printf("ID By Pass\n");
#else
//  	G_ID_Status = CHECK_ID();
#endif

	/*
			printf("0x1F000 = %X\n",ReadFlashData(0x1F000));
			printf("0x1F001 = %X\n",ReadFlashData(0x1F001));
			printf("0x1F002 = %X\n",ReadFlashData(0x1F002));
			printf("0x1F003 = %X\n",ReadFlashData(0x1F003));
			printf("0x1F004 = %X\n",ReadFlashData(0x1F004));
			printf("0x1F005 = %X\n",ReadFlashData(0x1F005));
			printf("0x1F006 = %X\n",ReadFlashData(0x1F006));
			printf("0x1F007 = %X\n",ReadFlashData(0x1F007));
	printf("=========================================\n");
			printf("0x1FE00 = %X\n",ReadFlashData(0x1FE00));
			printf("0x1FE01 = %X\n",ReadFlashData(0x1FE01));
			printf("0x1FE02 = %X\n",ReadFlashData(0x1FE02));
			printf("0x1FE03 = %X\n",ReadFlashData(0x1FE03));
			printf("0x1FE04 = %X\n",ReadFlashData(0x1FE04));
			printf("0x1FE05 = %X\n",ReadFlashData(0x1FE05));
			printf("0x1FE06 = %X\n",ReadFlashData(0x1FE06));
			printf("0x1FE07 = %X\n",ReadFlashData(0x1FE07));

	*/

	//	printf("Flash Current ADC = %d\n ", ((ReadFlashData(eAddrCurrent_Page7)<<8) + ReadFlashData(eAddrCurrent_Page7+4)));

	/*
		if(G_ID_Status == _OK)
		{
			printf("ID = OK\n");

			printf("%X\n",ReadFlashData(eAddrSpeed_Page0));
			if(ReadFlashData(eAddrSpeed_Page0)!= _FastRPM && ReadFlashData(eAddrSpeed_Page0)!= _SlowRPM)
			{
				printf("Data Flash is Null \n");
				SaveData2Flash(eAddrSpeed_Page0,_FastRPM);
				G_MotorSpeed = _FastRPM;
			}
			else
			{
				if(ReadFlashData(eAddrSpeed_Page0) == _FastRPM)
				{
					G_Status_Item  = eFastMode;
					printf("Fast Speed \n");
				}
				else if(ReadFlashData(eAddrSpeed_Page0) == _SlowRPM)
				{
					G_Status_Item  = eSlowMode;
					printf("Slow Speed \n");

				}
			}



		}
		else
		{
			printf("ID = NG\n");

		}
	*/

	printf("Hall Sensor= %d \n", HALL_STATUS);

	/* Enable PWMB NVIC */
	NVIC_EnableIRQ((IRQn_Type)(PWMA_IRQn));
	NVIC_EnableIRQ((IRQn_Type)(PWMB_IRQn));

	UH_OFF();
	UL_OFF();
	VH_OFF();
	VL_OFF();
	WH_OFF();
	WL_OFF();

	TIMER_Init();
	MotorLog_Init();
  TIMER2_Init_1ms();
	CheckDirection();

#if 1

	NVIC_SetPriority(WDT_IRQn, 0);

	NVIC_SetPriority(EINT0_IRQn, 1);
	/////////////////////////////////////////////////////////

	NVIC_SetPriority(GPIO_P0P1_IRQn, 1);

	///////////////////////////////////////////////////
	NVIC_SetPriority(TMR0_IRQn, 0);

	NVIC_SetPriority(TMR1_IRQn, 3);

#else

	NVIC_SetPriority(TMR0_IRQn, 0);
	NVIC_SetPriority(GPIO_P0P1_IRQn, 1);
	NVIC_SetPriority(EINT1_IRQn, 2);
	NVIC_SetPriority(TMR1_IRQn, 3);
#endif

	printf("Battery =%d\n", G_Voltage_Battery);
	// delayms(6000);

	WDT_Init();

	// 開機時檢查按鈕是否被壓著
	// if (StartButton == Down) {
	// StartButton = Down;
	// OverCurrent_Handler();

	// 設定一開始如果就有壓壓板這時不動
	/*		while (1) {
				GetADCValue();
				if(G_StartInAdc > (280))
				{
					G_PwmCMR=0;
					//	SetPWMCMR(G_PwmCMR);
				}else
				{
					G_PwmCMR=0;
						SetPWMCMR(G_PwmCMR);

					StartButton=Up;
					 break;
				}

				 if(varcount<200)
							{
					  aaa_ccw_even[varcount]=G_ScrewRPM;
							varcount++;
							}

		}
		*/

	//}
	/*C_Buzzer_ON;
	Delayms(5000);
	C_Buzzer_OFF;
	*/
	for (;;)
	{
		MotorLog_Process();
		
		 
   		if(stall_LED_flag==1)
		{
			
			//printf("%d I2 OVER_CURRENT_OVERLOAD_DELAY\n,", S_OverCurrentOverLoadCnt);
			G_BuzzerLED = eBehaving_CurrentOver;
			G_MotorStatus = eMotorStatus_OverCurrent;
			Buzzer_LED_Behaving(&G_BuzzerLED);
			Reset_TMR_Stop_10S();		Stop_TMR_Stop_10S();
			Start_TMR_Stop_10S();
			stall_LED_flag=0;
		}
			
		if (enter_TMR1_IRQHandler_flag == 1)
		{
			enter_TMR1_IRQHandler();
			enter_TMR1_IRQHandler_flag = 0;
		}
			
		
		if (StartButton == Down&&stall_flag==0)
		{
		
			
			if (gu8StartSpeed == HI)
			{
				motor_algorithm_HI();
			}
			else
			{
				motor_algorithm_LO();
			}
			
			// OverCurrent_Check();
			//G_PwmCMR=2210;
		}
		else
		{
			// printf("release");

			default_init();
		}
		
		if (g_clutch_done_event == 1)
		{

			//	printf("^%d,%d\n",G_ClutchBrakFlow,P32);

			if (ClutchBrake == Hi && G_ClutchBrakFlow == eClutchBrake_None)
			{
					//	printf("H\n");

				//	printf("   >_<1 I=%d, Duty=%d,  Dn=%X/Up=%X\n \n", G_Current , G_PwmCMR,G_Flg_ButtonDown , G_Flg_ButtonUp);
				//	printf("\n   >_<1 Dn=%X/Up=%X\n \n",G_Flg_ButtonDown , G_Flg_ButtonUp);
				S_DownKey = G_Flg_ButtonDown;
				S_UPKey = G_Flg_ButtonUp;

				G_ClutchBrakFlow = eClutchBrake_Hi;
			}

			if (ClutchBrake == Low && G_ClutchBrakFlow == eClutchBrake_Hi)
			{
				MotorLog_End();
				G_ClutchBrakFlow = eClutchBrake_Low;
				// printf("  L\n");
				//  printf("Motor Disable\n");

				Motor(DISABLE, G_Direction);
				Start_TMR_ReStart300ms();
				G_ReStar = DISABLE;

				//	printf("Low\n");

				//	printf(">_<3-ClutchBrake I=%d, Duty=%d **\n", G_Current , G_PwmCMR);

				G_BrakeCurrent = G_Current;

				G_Count++;

				if (G_BuzzerLED != eBehaving_LowBattery)
					G_BuzzerLED = eBehaving_OFF;

				G_ClutchBrakFlow = eClutchBrake_Scuess;

				C_D2_Blue_Off;
				C_NG_RED_OFF;
				C_OK_GREEN_ON;
#if (ClutchBrakeWithBuzzer == TRUE)
				C_Buzzer_ON;
#endif

				TIMER_Stop(TIMER1);
				Delayms(270);
				TIMER_Start(TIMER1);
				//	Delayms(30);

				//	C_D2_Blue_Off;

				//	G_BuzzerLED = eBehaving_ClutchOK_300ms_G_LED_OFF;
				//	Buzzer_LED_Behaving(&G_BuzzerLED);

				if (G_Status_Item == eSlowMode && G_Voltage_Battery > LowVoltage_11V)
					C_D2_Blue_On;

				Stop_TMR_MotorStall();
				Reset_TMR_MotorStall();

				G_ScrewRPM = 0;
				G_MotorRPM = 0;
				G_ClutchBrakFlow = eClutchBrake_Scuess;

				G_Flg_ButtonDown = S_DownKey;
				G_Flg_ButtonUp = S_UPKey;

				//	NVIC_EnableIRQ(TMR0_IRQn);
				//	NVIC_EnableIRQ(TMR1_IRQn);

				//		printf("\n>_<3 Dn=%X/Up=%X\n\n",G_Flg_ButtonDown , G_Flg_ButtonUp );
			}
		}
	}
}
















/*** (C) COPYRIGHT 2013 Nuvoton Technology Corp. ***/
