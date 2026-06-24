
#include <stdio.h>
#include "M051Series.h"
#include "string.h"
#include "PtsPta_Global.h"
#include "PtsPta_ADC.h"
#include "PtsPta_InputOutput.h"
#include "PtsPta_TypeDef.h"
#include "PtsPta_NVRAM.h"
#include "PtsPta_Motor.h"
#include "PtsPta_InputOutput.h"
#include "PtsPta_FMC.h"
#include "PtsPta_Protection.h"
#include "PtsPta_Init.h"
#include "MotorLog.h"






void PowerDownFunction(void)
{


	SCB->SCR = 4;

	CLK->PWRCON = (CLK->PWRCON & ~(CLK_PWRCON_PWR_DOWN_EN_Msk | CLK_PWRCON_PD_WAIT_CPU_Msk)) |
				  CLK_PWRCON_PD_WAIT_CPU_Msk | CLK_PWRCON_PD_WU_INT_EN_Msk;
	CLK->PWRCON |= CLK_PWRCON_PWR_DOWN_EN_Msk;

	__WFI();
}

void LED_Flicker_B(unsigned char Value)
{
	static unsigned int Count = 0;
	static unsigned int Times = 0;
	static unsigned char TurnOffLed = ON;

	

	if (Value == ON)
	{
		Count++;

		if (Count < 200)
		{
			if (TurnOffLed == ON)
			{
				C_D2_Blue_On;
			}

			if (Count == 50)
				Times++;

			if (Times == 5)
			{
				Times = 10;
				TurnOffLed = OFF;

				C_Buzzer_ON;
				TIMER_Stop(TIMER1);
				Delayms(300);
				TIMER_Start(TIMER1);
				Delayms(50);
				C_Buzzer_OFF;

				printf("Change Speed Mode\n");
				if (ReadFlashData(eAddrSpeed_Page0) == _FastRPM)
				{
					printf("* Slow Mode *\n");
					SaveData2Flash(eAddrSpeed_Page0, _SlowRPM);
					G_Status_Item = eSlowMode;
					C_D2_Blue_On;
				}
				else
				{
					printf("* Fast Mode *\n");
					SaveData2Flash(eAddrSpeed_Page0, _FastRPM);
					G_Status_Item = eFastMode;
				}
			}
		}
		else if (Count > 200 && Count < 400)
		{
			
			C_D2_Blue_Off;
		}

		if (Count > 400)
		{
			Count = 0;
		}
	}
	else
	{
		Count = 0;
		Times = 0;
		TurnOffLed = ON;
	}
}

/**
 * @brief       Port0/Port1 IRQ
 *
 * @param       None
 *
 * @return      None
 *
 * @details     The Port0/Port1 default IRQ, declared in startup_M051Series.s.
 */
unsigned char errorflag = 0;
unsigned int G_StallCnt;
extern unsigned int G_Voltage_Battery;
extern uint32_t varcount;
uint8_t stall_flag = 0;
extern volatile uint32_t t2;
void GPIOP0P1_IRQHandler(void)
{

	static unsigned char S_HallSensorCount = 0;
	static unsigned char BefHallSensor;

#if 1

	
	if (GPIO_GET_INT_FLAG(P0, BIT0))
	{
		GPIO_CLR_INT_FLAG(P0, BIT0);
	}
	else if (GPIO_GET_INT_FLAG(P0, BIT1))
	{
		GPIO_CLR_INT_FLAG(P0, BIT1);
	}
	else if (GPIO_GET_INT_FLAG(P0, BIT2))
	{
		GPIO_CLR_INT_FLAG(P0, BIT2);
	}
#endif


#if 0
			//嚙瘠嚙踝蕭嚙踝蕭嚙稻嚙踝蕭嚙罵嚙瞎
			Stop_TMR_MotorStall();
			Reset_TMR_MotorStall();

#else

#if (ScrewType == _BS_PType_4Nm5 || ScrewType == _BS_PType_3Nm)

#else // BT Type
	/*	CW		1 -> 3 -> 2 -> 6 -> 4 -> 5 -> 1
		CCW	1 -> 5 -> 4 -> 6 -> 2 -> 3 -> 1 */
	if (((((BefHallSensor == 3 && HALL_STATUS == 1) ||
		   (BefHallSensor == 2 && HALL_STATUS == 3) ||
		   (BefHallSensor == 6 && HALL_STATUS == 2) ||
		   (BefHallSensor == 4 && HALL_STATUS == 6) ||
		   (BefHallSensor == 5 && HALL_STATUS == 4) ||
		   (BefHallSensor == 1 && HALL_STATUS == 5)) &&
		  G_Direction == _CCW) ||
		 (((BefHallSensor == 1 && HALL_STATUS == 3) ||
		   (BefHallSensor == 3 && HALL_STATUS == 2) ||
		   (BefHallSensor == 2 && HALL_STATUS == 6) ||
		   (BefHallSensor == 6 && HALL_STATUS == 4) ||
		   (BefHallSensor == 4 && HALL_STATUS == 5) ||
		   (BefHallSensor == 5 && HALL_STATUS == 1)) &&
		  G_Direction == _CW)) &&
		G_MotorStatus == eMotorStatus_Normal)

#endif

	{

	
		Stop_TMR_MotorStall();
		Reset_TMR_MotorStall();

		S_HallSensorCount++;
		Start_TMR_CalcRPM();

#if (ScrewType == _BS_PType_4Nm5 || ScrewType == _BS_PType_3Nm)
		if (StartButton > Down && (Get_TMR_MotorRuning_1Min() * 20 > 100) && (Get_TMR_MotorRuning_1Min() < (_1Min - 1000)))
#elif (ScrewType == _PTA_B120 || ScrewType == _PTA_Lx300 || ScrewType == _BT_3Nm || ScrewType == _BT_2NmFast || ScrewType == _BS_1Nm2)
		if (StartButton == Down && (Get_TMR_MotorRuning_1Min() * 20 > 100) && (Get_TMR_MotorRuning_1Min() < (_1Min - 1000)))
#endif
		{
			Start_TMR_MotorStall();
		}
	}
	else
	{

#if (ScrewType == _BS_PType_4Nm5 || ScrewType == _BS_PType_3Nm)
		if (G_MotorStatus == eMotorStatus_Normal && StartButton > Down && (Get_TMR_MotorRuning_1Min() < (_1Min - 1000)) && (Get_TMR_MotorRuning_1Min() * 20 > 3000))
#else
		//		if(G_MotorStatus == eMotorStatus_Normal && StartButton == Down  && (Get_TMR_MotorRuning_1Min() < (_1Min - 1000)) && ((Get_TMR_MotorRuning_1Min() * 20  > 30000 && G_Direction == _CW) ||(Get_TMR_MotorRuning_1Min() * 20  > 50000 && G_Direction == _CCW)) )
		if (G_MotorStatus == eMotorStatus_Normal && StartButton == Down && (Get_TMR_MotorRuning_1Min() < (_1Min - 1000)) && (Get_TMR_MotorRuning_1Min() * 20 > 3000))
#endif
			G_StallCnt++;
		// printf("   %d\n",G_StallCnt);

#if (ScrewType == _BS_PType_4Nm5 || ScrewType == _BS_PType_3Nm)
		if (G_StallCnt > 5000 && G_MotorStatus == eMotorStatus_Normal && StartButton > Down)
#else
		if (G_StallCnt > 25 && G_MotorStatus == eMotorStatus_Normal && StartButton == Down)
#endif
		{
			if (Get_TMR_MotorRuning_1Min() * 20 > 70000)
			{
				printf("Force x%d\n", (Get_TMR_MotorRuning_1Min() * 20) / 1000);

				G_MotorStatus = eMotorStatus_Stop;
				Motor(DISABLE, G_Direction);
				G_BuzzerLED = eBehaving_MotorStall;
			}
			else
			{

				G_MotorStatus = eMotorStatus_Stall;
				Start_TMR_MotorStall();
				printf("x%d\n", (Get_TMR_MotorRuning_1Min() * 20) / 1000);
			}
		}
	}

#endif

#if (POLES2_SLOTS6)
	if (S_HallSensorCount > 5)
#elif (POLES4_SLOTS6)
	if (S_HallSensorCount > 11)
#endif
	{
	

#if 1
		G_MotorRPM = (60000000 / (Get_TMR_CalcRPM() * 20));



#if (ScrewType == _PTA_Lx300)

/*  嚙諍歹蕭 65.5
					   1 / 65.5 = 0.0153 =  (X *153)/ 10000		*/
		// 1/79.3=0.0126=(x*126)/10000
		if (StartButton == Up)
		{
			G_ScrewRPM = 0;
			G_MotorRPM = 0;
		}
		else if (G_ReStar == 1 && StartButton == Down)
		{
			// G_ScrewRPM = (G_MotorRPM * 153) // 10000;
			G_ScrewRPM = (G_MotorRPM * 126) / 10000; // jacob
		}



#endif

#endif
		Stop_TMR_ICalcRPM();
		Reset_TMR_CalcRPM();
		Start_TMR_CalcRPM();

		S_HallSensorCount = 0;
	}

	if ((G_ClutchBrakFlow == eClutchBrake_None || G_ClutchBrakFlow == eClutchBrake_Hi) && G_MotorStatus == eMotorStatus_Normal && G_ReStar == ENABLE)
	{

	
		{ // printf("a");
			MotorStart(ENABLE, G_Direction);
		}
	}

	BefHallSensor = HALL_STATUS;
}
extern unsigned char T_1ms;
extern unsigned char T_1ms222;

unsigned int L_TargetCount, StartCMR, S_MaxADC, S_MinADC;

//extern volatile uint32_t t;
//volatile uint32_t t2 = 0;
volatile uint32_t wait_5S = 0;
volatile uint8_t wait_5S_flag = 0;
// #define START_THRESHOLD 2000
#define START_HYST 10
/*    20 us      嚙踝蕭嚙磐嚙緩嚙篇嚙誕用了 3.6us 嚙踝蕭嚙窯嚙瞇 */

#define DEBOUNCE_MS 50

static uint8_t btnStable = Up;
static uint8_t btnLast = Up;
static uint32_t debounceCnt = 0;
//uint32_t t3 = 0, t4 = 0;
extern volatile uint8_t g_FoolProof;
extern uint8_t copy_StartButton;
uint32_t gpio_debunce_10ms = 0;
uint32_t jump_motor_stop_flag =0;
volatile uint32_t Press_Tool_Count=0;
extern uint8_t g_u8DebounceFlag;
volatile uint8_t stall_LED_flag=0;
extern uint8_t jstall_flag;
extern uint32_t tim2_g_u32Tick;
uint32_t tt_save=0;
uint8_t motorstage_protect_stage=0;
void TMR0_IRQHandler(void)
{
	static unsigned int S_Count, S_1ms, S_StartBtnDnCnt, S_StartBtnUpCnt;
	static unsigned char U_Phase, V_Phase, W_Phase;
	
	uint8_t btnNow;

	btnNow = G_StartInAdc > 300 ? Down : Up;


	TIMER_ClearIntFlag(TIMER0);

	
  Press_Tool_Count++;
	S_1ms++;

	/*	if((G_Current>4438))// radio 31.707 3170==>100A
		{
		
		   G_PwmCMR=0;
			
			Motor(DISABLE, G_Direction);
			//	P04=0;
			// P03=1;//po4=0p03=1==>green led
			
			G_BuzzerLED = eBehaving_CurrentOver;
			G_MotorStatus = eMotorStatus_OverCurrent;
			stall_flag=1;
	
		
		}
		*/
		
		

		//20260204 實驗記錄 堵轉保護臨界點測試
		//!!!! 100ms 刻度Press_Tool_Count= 5000 實測電流勾表 正轉鎖付完成61A 堵轉144A在360us內就會燒毀 經實測要在300us內如果電流大於65A一定盡盡保護超過這個時間點，電池保險司就會燒毀
		//目前最佳判斷點為100ms,電流為2060/31.707=65A則馬上停止馬達關掉pwm,目前測試點因為軟結合逆轉會因堵轉時間退不起來，其他硬結合正反轉和軟結合正轉均ok
		//目前這個迴圈是20us一次已經是最快了，一偵測到馬上就關斷馬達
		//傑哥建議電流值設在40A馬上關斷電流，除非他們換60A保險絲
		//目前這個區段內不能再加判斷式，一旦加，程式演算時間會不夠，造成堵轉點判斷條件會跑掉
	
	if (S_1ms >= 50) // 20 * 50 = 1000us = 1ms
	{

		T_1ms222++;
		S_1ms = 0;

		if (btnNow != btnLast)
		{
			debounceCnt = 0; // ??????霈?鈭?嚗????憪?閮????
			btnLast = btnNow;
		}
		else
		{
			if (debounceCnt < DEBOUNCE_MS)
				debounceCnt++;
			if (debounceCnt >= DEBOUNCE_MS)
			{
				btnStable = btnNow; // 蝣箄??敺??????湔??
				StartButton = btnStable;
			}
		}

	
	
	}
	S_Count++;

	if (TMR_Double_Enalbe.u8_OnOFF == ON)
		TMR_Double_Enalbe.u32_Count++;
	else
		TMR_Double_Enalbe.u32_Count = 0;

	if (TMR_ID_OK.u8_OnOFF == ON)
		TMR_ID_OK.u32_Count++;
	else
		TMR_ID_OK.u32_Count = 0;

	if (TMR_CalcRPM.u8_OnOFF == ON)
		TMR_CalcRPM.u32_Count++;
	else
		TMR_CalcRPM.u32_Count = 0;

	if (TMR_PWROff_24S.u8_OnOFF == ON)
		TMR_PWROff_24S.u32_Count++;
	else
		TMR_PWROff_24S.u32_Count = 0;

	if (TMR_Stop_10S.u8_OnOFF == ON)
		TMR_Stop_10S.u32_Count++;
	else
		TMR_Stop_10S.u32_Count = 0;

	if (TMR_PWROff_3S.u8_OnOFF == ON)
		TMR_PWROff_3S.u32_Count++;
	else
		TMR_PWROff_3S.u32_Count = 0;

	if (TMR_MotorRuning_1Min.u8_OnOFF == ON)
		TMR_MotorRuning_1Min.u32_Count++;
	else
		TMR_MotorRuning_1Min.u32_Count = 0;

	if (TMR_MotorTempOverHeat_3S.u8_OnOFF == ON)
		TMR_MotorTempOverHeat_3S.u32_Count++;
	else
		TMR_MotorTempOverHeat_3S.u32_Count = 0;

	if (TMR_PCBTempOverHeat_3S.u8_OnOFF == ON)
		TMR_PCBTempOverHeat_3S.u32_Count++;
	else
		TMR_PCBTempOverHeat_3S.u32_Count = 0;

	if (TMR_MotorStall.u8_OnOFF == ON)
	{
		TMR_MotorStall.u32_Count++;


		if ((Get_TMR_MotorStall() * 20) >= 100000 && G_ClutchBrakFlow == eClutchBrake_None && StartButton == Down && G_MotorStatus != eMotorStatus_Stop && G_ReStar == ENABLE) // 20us    /*200ms 嚙踝蕭嚙踝蕭*/

		{


			//	P31 = 1;
			G_MotorStatus = eMotorStatus_Stop;
			Motor(DISABLE, G_Direction);
				//	P04=0;
			// P03=0;//jacob
			//po4=0p03=0==>orange led 
			G_BuzzerLED = eBehaving_MotorStall;
			printf("Stl\n");
		}
	}
	else
		TMR_MotorStall.u32_Count = 0;

	if (TMR_ReStart300ms.u8_OnOFF == ON)
		TMR_ReStart300ms.u32_Count++;
	else
		TMR_ReStart300ms.u32_Count = 0;

	
if (G_PwmCMR > gu32MAXPWM)
	{
		G_PwmCMR = gu32MAXPWM;
	}
		SetPWMCMR(G_PwmCMR);
	


#if 1
	if (P23 == 1 && ((SYS->P2_MFP & SYS_MFP_P22_PWM2) == SYS_MFP_P22_PWM2) && G_Direction != _Brake && StartButton == Down && G_ReStar == ENABLE)
	{
		W_Phase++;

		if (W_Phase >= 2)
		{
			Motor(DISABLE, G_Direction);
			printf("~%d\n", G_Direction);
		}
	}
	else
		W_Phase = 0;

	if (P21 == 1 && ((SYS->P2_MFP & SYS_MFP_P20_PWM0) == SYS_MFP_P20_PWM0) && G_Direction != _Brake && StartButton == Down && G_ReStar == ENABLE)
	{
		V_Phase++;
		if (V_Phase >= 2)
		{
			Motor(DISABLE, G_Direction);
			printf("!%d\n", G_Direction);
		}
	}
	else
		V_Phase = 0;
	if (P25 == 1 && ((SYS->P2_MFP & SYS_MFP_P24_PWM4) == SYS_MFP_P24_PWM4) && G_Direction != _Brake && StartButton == Down && G_ReStar == ENABLE)
	{
		U_Phase++;
		if (U_Phase >= 2)
		{
			Motor(DISABLE, G_Direction);
			printf("@%d\n", G_Direction);
		}
	}
	else
		U_Phase = 0;
#endif

}

static uint8_t mu8DoubleCount;
unsigned char S_10ms = 0;
extern unsigned int Temp_var[3][200];
uint8_t enter_TMR1_IRQHandler_flag = 0;
static unsigned char S_1s = 0;
void TMR1_IRQHandler(void)
{


	TIMER_ClearIntFlag(TIMER1);


	//	if((Get_TMR_PWROff_24S()/100000)  == 5) /* 嚙踝蕭嚙踝蕭10 嚙踝蕭嚙踝蕭 嚙緣嚙踝蕭 reset  */
	// 	if(G_Direction != _Brake) /*嚙踝蕭嚙踝蕭嚙緬 嚙踝蕭嚙踝蕭嚙踝蕭 WatchDog */
	WDT_RESET_COUNTER(); /* 嚙踝蕭嚙踝蕭 嚙緹嚙踝蕭 */


	/******************************************************/
	/********   Printf Message  *******************************/
	/******************************************************/
	S_1s++;
	S_10ms++;
		enter_TMR1_IRQHandler_flag = 1;
}

void enter_TMR1_IRQHandler(void)
{

	static unsigned int S_Debounce10V5 = 0;
	static unsigned char S_Debounce10V5_11V = False;
	static unsigned char S_Flg_LowBattery = 0;
	static unsigned char S_Flg_DirIsBrakeOf10V5_11V = 0;
	static unsigned char S_Flag;
#if (ScrewType == _PTA_B120 || ScrewType == _PTA_Lx300 || ScrewType == _BT_3Nm || ScrewType == _BT_2NmFast || ScrewType == _BS_1Nm2)
	static unsigned int S_MiddleBrakeCnt = 0;
#endif
	GetADCValue();

	if (G_ID_Status == _NG)
		Buzzer_LED_Behaving(&G_BuzzerLED);

	if (G_ID_Status == _NG)
	{

	if (1) // id idef remove jacob 20250516
		{
			G_ID_Status = _OK;
			Reset_TMR_PWROff_3S();
			Stop_TMR_PWROff_3S();
			Reset_TMR_PWROff_24S();
			Stop_TMR_PWROff_24S();

			if (G_Voltage_Battery < LowVoltage_10V5)
			{
				#ifdef jacob == 1
				printf("		##  %d > V ##\n\n", LowVoltage_10V5);
#endif

				C_BAT_RED_OFF;
				C_PtsPta_Buzzer_OFF;

				
				Buzzer_LED_Behaving(&G_BuzzerLED);
			}
			else if (LowVoltage_10V5 <= G_Voltage_Battery && G_Voltage_Battery < LowVoltage_11V)
			{
				printf("		## %d< V <%d\n\n", LowVoltage_10V5, LowVoltage_11V);

				
				Buzzer_LED_Behaving(&G_BuzzerLED);
			}
			else
			{
				printf("		## %d < V\n\n", LowVoltage_11V);
				Start_TMR_PWROff_3S();
				Start_TMR_PWROff_24S();
				
				Buzzer_LED_Behaving(&G_BuzzerLED);
			}
		}
	}

	if (S_1s == 200) //  5ms *200 = 1000ms =  1s
	{
		S_1s = 0;

		if (G_ID_Status == _NG)
		{
			printf("ID_NG\n");
			G_BuzzerLED = eBehaving_ConnectButIDNotPass;
		}
		else
		{

			if (StartButton == Up) // jacob 20260306
			{
				//	printf("%d, %d, %d=%d%%, I=%d :%d, V=%d, %d, %d/%d/%d %d/%d/%d , %d/%d, %d/%d, \n\n",G_Direction , G_ScrewRPM , G_PwmCMR , (PWMA->CMR0*100)/ PWMA->CNR0 , G_Current , ADC2Voltage(G_Current), G_Voltage_Battery , StartButton ,G_NTC_PCB , G_NTC_Motor , G_NTC_Battery,G_PCBStatus,G_MotorStatus,G_BatteryStatus,((Get_TMR_PWROff_3S()*20)/1000000),((Get_TMR_PWROff_24S()*20)/1000000),G_StallCnt , G_ReStar);
				//	printf("%d, %d, %d=%d%%, I=%d, V=%d, %d, %d/%d/%d %d/%d/%d , %d/%d, %d,%d, \n\n",G_Direction , G_ScrewRPM , G_PwmCMR , (PWMA->CMR0*100)/ PWMA->CNR0 , G_Current ,/* ADC2Voltage(G_Current),*/ G_Voltage_Battery , StartButton ,G_NTC_PCB , G_NTC_Motor , G_NTC_Battery,G_PCBStatus,G_MotorStatus,G_BatteryStatus,((Get_TMR_PWROff_3S()*20)/1000000),((Get_TMR_PWROff_24S()*20)/1000000),G_StallCnt , G_ReStar);
				printf("%d, %d, %d, [%d/%d, %d, ], {%d/%d, %d}, %d, %d, [%d, %d", G_Direction, G_ScrewRPM, G_PwmCMR

					   ,
					   G_Current, gu32MaxCurrent, G_Voltage_Battery

					   ,
					   G_NTC_PCB, G_NTC_Motor, G_PCBStatus

					   ,
					   ((Get_TMR_PWROff_24S() * 20) / 1000000), G_StallCnt

					   ,
					   G_Flg_ButtonUp, G_StartInAdc);

				//	printf("   StrInAdc=%d, %d",G_StartInAdc , tmp_RPM[G_StartInAdc - 260 ]);

				printf("\n\n");
			}
		}
	}

	if (G_ID_Status == _NG)
	{

		//	LED_InterlaceFlicker();
	}
	else
	{

#if (ScrewType != _BS_PType_4Nm5 && ScrewType != _BS_PType_3Nm)
		CheckDirection();
#endif

#if (ScrewType == _BS_PType_4Nm5 || ScrewType == _BS_PType_3Nm)
		if (TMR_ReStart300ms.u8_OnOFF == ON && (((Get_TMR_ReStart300ms() * 20) / 1000) > 250) /*&&  (StartButton  < Up)*/ /* && (G_NTC_PCB < PCB_TEMP_70)*/)
#elif (ScrewType == _PTA_B120 || ScrewType == _PTA_Lx300 || ScrewType == _BT_3Nm || ScrewType == _BT_2NmFast || ScrewType == _BS_1Nm2)
		if (G_ScrewRPM == 0 && TMR_ReStart300ms.u8_OnOFF == ON && (((Get_TMR_ReStart300ms() * 20) / 1000) > 400) && (StartButton == Up) /* && (G_NTC_PCB < PCB_TEMP_70) */)
#endif
		{
			//			printf("								500\n");
			G_ReStar = ENABLE;
		}

		if (TMR_ReStart300ms.u8_OnOFF == ON && (((Get_TMR_ReStart300ms() * 20) / 1000) > 80))
		{
			UH_OFF();
			VH_OFF();
			WH_OFF();

			UL_OFF();
			VL_OFF();
			WL_OFF();
		}

#if (ScrewType == _BS_PType_4Nm5 || ScrewType == _BS_PType_3Nm)
		if (StartButton > Down)
#elif (ScrewType == _PTA_B120 || ScrewType == _PTA_Lx300 || ScrewType == _BT_3Nm || ScrewType == _BT_2NmFast || ScrewType == _BS_1Nm2)
		if (StartButton == Down)
#endif
		{
			//	printf("Dn\n");
			S_Flag = TRUE;
			Reset_TMR_PWROff_24S();
			Reset_TMR_PWROff_3S();
			if ((G_Voltage_Battery < LowVoltage_10V5) && (G_ScrewRPM == 0))
			{
				S_Debounce10V5++;
			}
			else
				S_Debounce10V5 = 0;

			
			if (G_Voltage_Battery < LowVoltage_11V && (Get_TMR_MotorRuning_1Min() * 20 < 200))
			{
				S_Debounce10V5_11V = TRUE;
			}

			if (G_Voltage_Battery < LowVoltage_11V && G_ScrewRPM == 0 && G_Direction == _Brake && S_Flg_DirIsBrakeOf10V5_11V == 0 && G_3STimeOut == False)
			{
				printf("123\n");
				S_Flg_DirIsBrakeOf10V5_11V = 1;
				C_Buzzer_ON;
				C_NG_RED_ON;
				TIMER_Stop(TIMER1);
				Delayms(50);
				TIMER_Start(TIMER1);
				Delayms(50);
				C_Buzzer_OFF;
				C_NG_RED_OFF;
			}

			if ((S_Debounce10V5 >= 60) /*&& (G_Direction != _Brake)*/ && (S_Flg_LowBattery == 0))
			{
				G_Flg_ButtonUp = 0;
				S_Flg_LowBattery = 1;
				printf("low battery\n");
				printf("%d%d%d\n", ((SYS->P2_MFP & SYS_MFP_P24_PWM4) ? (1) : (0)), ((SYS->P2_MFP & SYS_MFP_P22_PWM2) ? (1) : (0)), ((SYS->P2_MFP & SYS_MFP_P20_PWM0) ? (1) : (0)));
				printf("%d%d%d\n", P25, P23, P21);
				G_BuzzerLED = eBehaving_OutOfBattery;
			}
#if (ScrewType == _BS_PType_4Nm5 || ScrewType == _BS_PType_3Nm)
			else if (G_Direction != _Brake && G_Voltage_Battery > LowVoltage_10V5 && S_Debounce10V5 == 0 && G_ReStar == ENABLE /* && G_ScrewRPM == 0 */)
#elif (ScrewType == _PTA_Lx300 || ScrewType == _BS_1Nm2)
			else if (G_Direction != _Brake && G_Voltage_Battery > LowVoltage_10V5 && S_Debounce10V5 == 0 && G_ReStar == ENABLE && G_ScrewRPM == 0 && G_StartInAdc > START_THRESHOLD)
#endif

			{
				if ((G_Flg_ButtonDown & 0x01) == 0)
				{
					if (G_PCBStatus == ePCBStatus_Normal && G_MotorStatus == eMotorStatus_Normal && G_BatteryStatus == eBatteryStatus_Normal) //( G_NTC_Motor < MOTOR_TEMP_90 && G_NTC_PCB < PCB_TEMP_80 )
					{

						Stop_TMR_ReStart300ms();
						Reset_TMR_ReStart300ms();
						G_Flg_ButtonDown = 1;
						G_Flg_ButtonUp = 0;

						// PWMMinCMR; //(PWMA->CNR0 / 2);

						S_MaxADC = 261;
						S_MinADC = 260;

						G_3STimeOut = False;

						gu32MaxCurrent = G_Current = 0;

						printf("\n");

						printf("Dn=");
						if (G_Status_Item == eFastMode)
							printf("F:%d\n", G_Direction);
						else if (G_Status_Item == eSlowMode)
							printf("*S\n");
						else if (G_Status_Item == eIDError)
							printf("** ID Error **\n");

						printf("HS=%d\n", HALL_STATUS);

						printf("V=%d\n", G_Voltage_Battery);

						printf("\n");

						G_BuzzerLED = eBehaving_OFF;
						G_StallCnt = 0;

						if (G_Status_Item == eSlowMode && G_Voltage_Battery > LowVoltage_11V)
							C_D2_Blue_On;
						//	S_StallCount = 0;

#if (ScrewType == _BS_PType_4Nm5 || ScrewType == _BS_PType_3Nm)
						G_Direction = _Brake;
						CheckDirection();
#endif

						TIMER_Stop(TIMER0);
						TIMER_Stop(TIMER1);

						UH_OFF();
						VH_OFF();
						WH_OFF();

						UL_ON();
						VL_ON();
						WL_ON();

						Delayms(20);
						TIMER_Start(TIMER0);
						TIMER_Start(TIMER1);

						UL_OFF();
						VL_OFF();
						WL_OFF();

						Delayms(20);

#if (ScrewType == _PTA_Lx300)

						
					if(SPEED == HI )
					{
						printf("Speed HI\n");
						gu8StartSpeed = HI;
					
						
					}
					else
					{

						printf("Speed LO\n");
						gu8StartSpeed = LO;
					
					}

#endif

						LIGHT_ON;
						MotorStart(ENABLE, G_Direction);
						MotorLog_Start();
						Start_TMR_ID_OK(); // C_Buzzer_ON;
						G_StartupDirectin = G_Direction;

						Reset_TMR_PWROff_3S();
						Stop_TMR_PWROff_3S();
						Reset_TMR_PWROff_24S();
						Stop_TMR_PWROff_24S();
						Reset_TMR_Stop_10S();
						Stop_TMR_Stop_10S();
						Start_TMR_MotorRuning_1Min();

						NVIC_EnableIRQ(GPIO_P0P1_IRQn);
					
					}
				
				}
			}

				else if(G_Direction == _Brake && ((G_Flg_ButtonUp == 1 && G_Flg_ButtonDown == 0)||(G_IsFirstBtnDwn == False&&G_Flg_ButtonUp == 0 && G_Flg_ButtonDown == 0)))
				{
					LIGHT_ON;
					printf("Brake\n");
					G_Flg_ButtonUp = 0;		G_Flg_ButtonDown = 1; 	
				
					WDT_Close();
					TIMER_Stop(TIMER0); 
					TIMER_Stop(TIMER1); 				
        
					C_NG_RED_ON; 
					C_Buzzer_ON;
					Delayms(500);					
					C_NG_RED_OFF;	
					C_Buzzer_OFF;	
					Delayms(100);
					C_Buzzer_ON;					
					Delayms(200);
					C_Buzzer_OFF;					
					
					WDT_Init(); 
					TIMER_Start(TIMER0); 	
					TIMER_Start(TIMER1); 	
				
				}
				
			if(G_Flg_ButtonDown == 1 &&  S_Debounce10V5_11V == TRUE && G_3STimeOut == False && G_Direction != _Brake  && G_PCBStatus == ePCBStatus_Normal && G_MotorStatus == eMotorStatus_Normal && G_BatteryStatus == eBatteryStatus_Normal)
			{

				G_BuzzerLED = eBehaving_LowBattery;
			}
		}


		else if (StartButton == Up && S_Flag == TRUE)
		{

			if ((G_Flg_ButtonUp & 0x01) == 0)
			{

				MotorLog_End();
				printf("\nUp\n");
				StartCMR = 110;
				LIGHT_OFF;

				if (G_Flg_ButtonDown == 1 && S_Debounce10V5_11V == TRUE && G_3STimeOut == False && G_Direction != _Brake && G_PCBStatus == ePCBStatus_Normal && G_MotorStatus == eMotorStatus_Normal && G_BatteryStatus == eBatteryStatus_Normal)
				{

					G_BuzzerLED = eBehaving_Idle_0s5;
					Buzzer_LED_Behaving(&G_BuzzerLED); /* 嚙踝蕭 S_Count = 0 */
				}



				

				UL_OFF(); WL_OFF(); VL_OFF();
				G_BrakeCurrent = 0;
				//		if((SYS->P2_MFP) == 0)			printf(" keyUp ==>  UP_Mos=off,");		else			printf(" keyUp ==>  UP_Mos=on,");
				//		printf(" %d %d %d\n",P21,P23,P25);

//				G_PwmCMR = PWMMinCMR;

				Start_TMR_ReStart300ms();
#if (ScrewType != _BS_PType_4Nm5 && ScrewType != _BS_PType_3Nm)
				G_ReStar = DISABLE;
#endif

				G_StallCnt = 0;

				Stop_TMR_MotorStall();
				Reset_TMR_MotorStall();

				Stop_TMR_MotorRuning_1Min();
				Reset_TMR_MotorRuning_1Min();

				G_ScrewLock = FALSE;
				S_Debounce10V5 = 0;
				S_Debounce10V5_11V = FALSE;
				S_Flg_LowBattery = 0;
				G_Flg_ButtonUp = 1;
				C_D2_Blue_Off;

				if (G_PCBStatus == ePCBStatus_Normal && G_MotorStatus == eMotorStatus_Normal && G_BatteryStatus == eBatteryStatus_Normal)
				{
					C_NG_RED_OFF; // printf("11.Red off\n");
				}

				G_IsFirstBtnDwn = True;

				Reset_TMR_MotorTempOverHeat_3S();
				Stop_TMR_MotorTempOverHeat_3S();


				if (G_Status_Item == eFastMode || G_Voltage_Battery < LowVoltage_10V5)
				{

					Reset_TMR_PWROff_3S();		Stop_TMR_PWROff_3S();
					Reset_TMR_PWROff_24S();	Stop_TMR_PWROff_24S();
					Start_TMR_PWROff_3S();
					Start_TMR_PWROff_24S();

					G_Flg_ButtonDown = 0;
					LED_Flicker_B(OFF);
				}

				if (G_ClutchBrakFlow != eClutchBrake_Scuess && G_PCBStatus == ePCBStatus_Normal && G_MotorStatus == eMotorStatus_Normal && G_BatteryStatus == eBatteryStatus_Normal && Get_TMR_MotorRuning_1Min() < _1Min)
				{

					if (G_Direction == _Brake)
					{

						if (mu8DoubleCount == 0)
						{
							printf("11=%d\n", ((Get_TMR_Double_Enable() * 20) / 1000));

							Reset_TMR_Double_Enable();
							Start_TMR_Double_Enable();
							mu8DoubleCount++;
						}
						else if (mu8DoubleCount == 1 && (((Get_TMR_Double_Enable() * 20) / 1000) < 500))
						{
							printf("22=%d\n", ((Get_TMR_Double_Enable() * 20) / 1000));
							// LIGHT_ON;
							mu8DoubleCount = 0;
						}
					
					}
					else
					{
						if(gu8BrakeStop == FALSE)
						{
					
							C_NG_RED_ON;			C_Buzzer_ON;
							
			 				WDT_Close();
						
							TIMER_Stop(TIMER1); 					
							Delayms(300);				
							Delayms(300);				
							Delayms(21);					
							TIMER_Start(TIMER1); 			
						
							WDT_Init();						
			
							C_NG_RED_OFF;			C_Buzzer_OFF;					
							G_ScrewRPM = 0;
							G_MotorRPM = 0;
						}
					}
				}

				Reset_TMR_MotorRuning_1Min();
				Stop_TMR_MotorRuning_1Min();
				if (G_Status_Item == eSlowMode)
				{
					C_D1_Red_Off;
					if (G_Voltage_Battery > LowVoltage_11V)
						C_D2_Blue_On;
					G_Flg_ButtonDown = 0;

					Reset_TMR_PWROff_3S();		Stop_TMR_PWROff_3S();
					Reset_TMR_PWROff_24S();		Stop_TMR_PWROff_24S();
					Start_TMR_PWROff_3S();	
					Start_TMR_PWROff_24S();
					LED_Flicker_B(OFF);
				}
				
				if(G_MotorStatus == eMotorStatus_Stop ||G_MotorStatus == eMotorStatus_OverCurrent||G_MotorStatus == eMotorStatus_Stall)
				{
					Reset_TMR_Stop_10S();		Stop_TMR_Stop_10S();
					Start_TMR_Stop_10S();
				}

				G_ClutchBrakFlow = eClutchBrake_None;
				gu8BrakeStop = FALSE;
			}

			
		}

		///////////////////////////////////////
		/*    嚙畿嚙緲 嚙瘩StartButton Down / Up            */
		////////////////////////////////////////

		if ((G_Direction == _Brake) && (((Get_TMR_Double_Enable() * 20) / 1000) > 500) && mu8DoubleCount == 1)
		{
			printf("Reset Double\n");
			Reset_TMR_Double_Enable();
			Stop_TMR_Double_Enable();
			mu8DoubleCount = 0;
		}

#if (ScrewType == _PTA_B120 || ScrewType == _PTA_Lx300 || ScrewType == _BT_3Nm || ScrewType == _BT_2NmFast || ScrewType == _BS_1Nm2)

		if (G_StartupDirectin != G_Direction)
			S_MiddleBrakeCnt++;
		else
			S_MiddleBrakeCnt = 0;

		/* 嚙畿嚙緲 嚙畿嚙賞中 嚙篁嚙踝蕭嚙踝蕭 嚙踝蕭V嚙踝蕭  */
		if (G_StartupDirectin != G_Direction && G_ScrewRPM != 0 && S_MiddleBrakeCnt >= 2)
		{
			printf("*Error*\n");
			G_ScrewRPM = 0;
			G_MotorRPM = 0;
			Motor(DISABLE, G_Direction);
			Stop_TMR_MotorStall();
			Reset_TMR_MotorStall();
		}
#endif

		
		Buzzer_LED_Behaving(&G_BuzzerLED);
		PCB_Temperature_Check();
		Motor_Temperature_Check();
	
		//	OverCurrent_Check();
				//BatteryNTC_Check();

		if (Get_TMR_ID_OK() == _1S) // 1S
		{
			C_Buzzer_OFF;
			Stop_TMR_ID_OK();
			Reset_TMR_ID_OK();
		}

		if((Get_TMR_PWROff_24S() > _24S) && G_ID_Status  != _NG)//24S
		{
			 	printf("                                ** 24s  Power off **\n");

				C_OK_GREEN_ON;	C_BAT_RED_ON;	C_NG_RED_ON;

				TIMER_Stop(TIMER1); 	Delayms(50);
				
				C_PWRKeep_OFF;
		}

		if((Get_TMR_Stop_10S() >= _10S) && G_ID_Status  != _NG)//24S
		{

		// 	printf("                                                                               ** 10s  **\n");

			G_MotorStatus = eMotorStatus_Normal;

		}

		
		if ((Get_TMR_PWROff_3S() > _3S) && G_ID_Status != _NG) // 5s
		{
			printf("%d                 ** 3s LED OFF and Buzzer OFF **\n", StartButton);


			if (G_Direction == _Brake)
				;
			else
				LIGHT_OFF;

			C_OK_GREEN_OFF;
			C_D1_Red_Off;
			C_D2_Blue_Off;
			C_NG_RED_OFF;
			C_Buzzer_OFF;

			G_ScrewRPM = 0;
			G_MotorRPM = 0;
			G_BuzzerLED = eBehaving_OFF;
			G_3STimeOut = True;
			Reset_TMR_PWROff_3S();
			Stop_TMR_PWROff_3S();
		}
	}
}
uint32_t tim2_g_u32Tick=0;
uint32_t tim2_g_u32Tick_222=0;
void TMR2_IRQHandler(void)//1ms
{
    // ??????
    TIMER_ClearIntFlag(TIMER2);
    MotorLog_Tick1ms();

   
    tim2_g_u32Tick++;
	tim2_g_u32Tick_222++;
}
/**
 * @brief       Port2/Port3/Port4 IRQ
 *
 * @param       None
 *
 * @return      None
 *
 * @details     The Port2/Port3/Port4 default IRQ, declared in startup_M051Series.s.
 */
void GPIOP2P3P4_IRQHandler(void)
{

	if (GPIO_GET_INT_FLAG(P3, BIT3))
	{
		GPIO_CLR_INT_FLAG(P3, BIT3);
		printf("P3.3 INT occurred.\n");
	}
	else
	{
		P2->ISRC = P2->ISRC;
		P3->ISRC = P3->ISRC;
		P4->ISRC = P4->ISRC;
		printf("Un-expected interrupts.\n");
	}
}

/*---------------------------------------------------------------------------------------------------------*/
/* ADC interrupt handler                                                                                   */
/*---------------------------------------------------------------------------------------------------------*/

uint8_t g_u8DebounceFlag = 0;
extern uint32_t gpio_debunce_10ms;
volatile uint8_t g_clutch_done_event = 0;

void EINT0_IRQHandler(void)
{
	static unsigned char S_DownKey, S_UPKey;

	if (GPIO_GET_INT_FLAG(P3, BIT2))
	{
		GPIO_CLR_INT_FLAG(P3, BIT2);
		// NVIC_DisableIRQ(TMR0_IRQn);
		// NVIC_DisableIRQ(TMR1_IRQn);
		if (StartButton == Down)
			g_clutch_done_event = 1;
	}
}

