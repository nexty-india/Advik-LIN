/*
***********************************************************************************************************************
*
* Copyright (c) 2015, Infineon Technologies AG
* All rights reserved.
*
* Redistribution and use in source and binary forms, with or without modification,are permitted provided that the
* following conditions are met:
*
*   Redistributions of source code must retain the above copyright notice, this list of conditions and the  following
*   disclaimer.
*
*   Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
*   following disclaimer in the documentation and/or other materials provided with the distribution.
*
*   Neither the name of the copyright holders nor the names of its contributors may be used to endorse or promote
*   products derived from this software without specific prior written permission.
*
* THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
* INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
* DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE  FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
* SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
* WHETHER IN CONTRACT, STRICT LIABILITY,OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT  OF THE
* USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*
**********************************************************************************************************************/

/*******************************************************************************
**                             Author(s) Identity                             **
********************************************************************************
** Initials     Name                                                          **
** ---------------------------------------------------------------------------**
** DM           Daniel Mysliwitz                                              **
** BG           Blandine Guillot                                              **
*******************************************************************************/

/*******************************************************************************
**                          Revision Control History                          **
********************************************************************************
** V3.8.7: 2016-11-11, DM:   SVM update                                       **
** V4.0.0: 2020-04-15, BG:   Updated revision history                         **
** V4.0.1: 2020-07-21, BG:   EP-439: Formatted .h/.c files                    **
*******************************************************************************/

/*******************************************************************************
**                                  Abstract                                  **
********************************************************************************
** BLDC: Motor Drive with Sensorless FOC for the QBL4208-61-04-013 motor      **
********************************************************************************
** Use the RefSpeed received via LIN as reference speed for the BLDC Motor.   **
** It is suggested to send speed commands with a separate board running       **
** with the "LIN Master" example.                                             **
*******************************************************************************/

#include "tle_device.h"
#include <int.h>
#include "linmain.h"
#include "genLinConfig.h"
#include "lin_driver_api.h"
#include "Mat.h"
#include "Emo_RAM.h"
#include "Emo.h"
#include "Diagnostics.h"
#include "main.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
/*******************************************************************************
**                      Private Macro Definitions                             **
*******************************************************************************/
uint8 ucMain_iTime5ms;
uint8 ucMain_iTime50ms;
uint8 ucMain_iTime100ms;
uint8 ucMain_iTime450ms;
uint8 ucMain_iTime20s;
uint8 ucMain_iTime1s;
uint16 ucMain_iTime5s;
uint8  ucMain_iTime8s;
uint8  ucMain_iTime10s;


bool neverComeFlag = 0;
bool PWM_md_set_Flg = 1;
bool lowSideHysterFlag = 0;
bool highSideHysterFlag = 0;
bool OffSideHysterFlag = 0;

uint16 EWP_Target_Value_Perc;
uint8 set_speed_pcnt =0U;


sint16 minSpeed,maxSpeed = 0;



sint16 get_SpeedRPM,set_SpeedRPM;
uint16 final_currCount = 0U;
uint8 duty_percent = 0U;
uint16_t dutyIC_Counter= 0;
uint32 rms_A;
uint8 diagnosIndx =0U;
float32 Flow_LPM;
uint16_t estimatedDryRunCurr = 0U;
uint16 estimated_currCount = 0U;
uint8_t speedInfoPercent = 0U;

uint8 Pump_State;
uint8 MotorState_SM;
uint32_t FS_period_us;


uint8 ucMain_LIN_motor_status_DB5 =0u;
uint8 ucMain_LIN_motor_status_DB6 =0u;
uint8 ucMain_LIN_motor_status_DB7 =0u;



volatile bool ucMain_iTime1ms;
volatile bool PowerON_dryrunTest8Secflag = false;
sint16 ActSpeedArr[10];
uint8_t speed_index = 0;
bool blockingLowerDutyFlag;
uint16 diffinRPM_minMAX =0;
bool LIN_startFlag =1;

sint16 Phase_Actual_Curr_buff[16];
sint16 Phase_Curr_finalVaue=0;
float actualcurr_LIN;
uint8_t LIN_postRUN_counter,LIN_postRUN_ProcessDone,SleepModeCounter;
bool emergnecy_run_flag = 0;
uint8_t emergnecy_run_counter;
uint8 system_curr;
extern  sint16 Real_Id,Imag_Iq,Real_Vd,Imag_Vq;  

float Emo_currentFromPower = 0;
float curr_acutal = 0;

extern sint16 PhaseA_Curr_buf[100];
extern error_t Error_flag_t;
extern LIN_frame_t LIN_frame;
extern uint16 input_PWM_Per,capDC;

extern volatile uint16_t Status500uSec_Timer;

extern bool read_flag;
extern uint16 head;
extern uint8 timeIn_Ms;
extern uint8 rd_PWM_insideWhile;
extern uint16 blockDiagnosStart;
extern uint8_t timeroverflow;
extern uint8_t prv_timeroverflow;
extern volatile sint16 R0mioffs;
extern int16_t Temp_inDegree;
extern volatile bool Derating_flag_start;
extern uint8_t overcurrShrtCKT ;



void (*fPtr_Diagnostic[7])(void);
void (*fPtr_stateMachine[3])(void);


void (*fPtr_Diagnostic[7])(void) = \
  {
    &vMain_iCheckInternal_Temperature,
    &vMain_iCheckBattery,
    &vCheck_blocking,
    &vCheck_DryRun,
    &vCheck_DriverFault,
		&vCheck_UnderSpeed,
    &vDiagnostic_out
  };


void (*fPtr_stateMachine[3])(void) = \
  {
    &vMainRun,
    &vMainStandby,
    &vMainDerate
  };




/*******************************************************************************
**                      Private Variable Definitions                          **
*******************************************************************************/

	

/*******************************************************************************
**                      Private Constant Definitions                          **
*******************************************************************************/

/*******************************************************************************
**                      Global Function Definitions                           **
*******************************************************************************/





/*******************************************************************************
**                      Private Function Definitions                          **
*******************************************************************************/
void vMainRun(void)
{
  Main_lStartMotor();
	
#if MOTOR_DIRECTION_CCW	
#if PVCMT_7HZ_PWM || PVCMT_LIN_MODE
  Emo_setspeedreferenz(-(sint16)set_SpeedRPM);
#endif
#else 	
#if PVCMT_7HZ_PWM || PVCMT_LIN_MODE
  Emo_setspeedreferenz((sint16)set_SpeedRPM);
#endif
#endif
}

void vMainStandby(void)
{
  Main_lStopMotor();
}

void vMainDerate(void)
{
  Emo_setspeedreferenz(DERATE_RPM);
}


void vMain_Shutdown(void)
{
  Main_lStopMotor();
}


uint8_t tsting_sleepmode_counter;

void vMain_PumpActiveMode(void)
{
	
	
	/* 500uSec Time Base */
	if(Status500uSec_Timer >=1)
	{
		Status500uSec_Timer = 0;
#if PVCMT_PWM_MODE_ONLY		
		if((getStatusOutTimer()) <= ((timeIn_Ms)>>1) )
		{
			PORT_ChangePin((uint8_t)1, PORT_ACTION_SET);				/* SET PWM High */
		}
		else
		{
			PORT_ChangePin((uint8_t)1, PORT_ACTION_CLEAR);			/* time to read PWM */
		}
		
		if((getStatusOutTimer()) >= ((uint16_t)(timeIn_Ms)))
		{
			setStatusOutTimer((uint8_t)0);
		}	
#endif 
	}
	
  /* 1ms Time Base */
  if(ucMain_iTime1ms==1)
  {
		blockDiagnosStart++;
		
#if PVCMT_PWM_MODE_ONLY		
    dutyIC_Counter++;
    if(dutyIC_Counter >= DUTY_INPCAP_COUNTER)
    {
			dutyIC_Counter = RESET;
      duty_percent = RESET;
			input_PWM_Per = RESET;
			Error_flag_t.PWMSignal_NotinRange_error = false;
			Error_flag_t.No_PWMSingal_error = true;
			Error_flag_t.PWM_DutyLess_error = false;
			
			if((!Error_flag_t.DryRun_error) && (!Error_flag_t.Stall_error) && (!Error_flag_t.OverTemp_error) &&  (!Error_flag_t.Supply_error)  && (!Error_flag_t.OverCurr_error) && (!Error_flag_t.Driver_fault) &&(!Error_flag_t.UnderTemp_error) )
			{
				setRefMotorRPM(MAX_RPM); 
				setMotorState(RUN_STATE);
				setPumpState(PUMP_ACTIVE_MODE);
				rd_PWM_insideWhile = 0;
			}
    }

		if(Error_flag_t.PWMSignal_NotinRange_error)
		{
			setRefMotorRPM(MAX_RPM); 
			setMotorState(RUN_STATE);
			setPumpState(PUMP_ACTIVE_MODE);
		}
    StatusOut();
#endif		
    ucMain_iTime1ms=0;
    ucMain_iTime5ms++;	

#if PVCMT_LIN_MODE    
    if (l_flg_tst_RefSpeed())
    {
      if(l_u16_rd_Req_MODE())
      {
        l_flg_clr_RefSpeed();
        setMotorState(STANDBY_STATE);
        setPumpState(PUMP_BOOTLOADER_MODE);
        Main_lStopMotor();
        set_rdPWM_signalStatus(RESET);
      }
				/* get the RefSpeed sent via LIN */    
				l_flg_clr_RefSpeed();
				PWM_md_set_Flg = 1;
				EWP_Target_Value_Perc = l_u16_rd_RefSpeed();
				LIN_frame.Lin_target_Spd_pcnt = EWP_Target_Value_Perc;
				LIN_frame.Lin_wakeup = true;
				if((EWP_Target_Value_Perc == 0)|| (EWP_Target_Value_Perc == 255)){
					set_speed_pcnt = 0;
					duty_percent = set_speed_pcnt;
				}
				else{
					set_speed_pcnt = (EWP_Target_Value_Perc* LIN_CMD_RAW_FACTOR)+1;
					duty_percent = set_speed_pcnt;				
				}
				LIN_frame.LIN_postRUN_req = 0;
				emergnecy_run_flag = 0;
				emergnecy_run_counter = 0;
    }
#endif		
  }
  
  
  /* 5ms Time Base */
  if(ucMain_iTime5ms>= FIVE_MS_TIMER)
  {
    ucMain_iTime5ms=RESET;
    ucMain_iTime50ms++;
    ucMain_iTime100ms++;
		ucMain_iTime450ms++;
    vMain_iCheckCurrent();
    get_SpeedRPM = ((sint16)Emo_GetSpeed());
		
			if(speed_index < 10){
				ActSpeedArr[speed_index] = getActMotorRPM();	
				speed_index++;
			}
			else
			{
				blockingLowerDutyFlag  =1;
			}
  }
  
  /* 50ms Time Base */
  if(ucMain_iTime50ms>= FIFTY_MS_TIMER)
  {
    ucMain_iTime50ms= RESET;
    ucMain_iTime1s++;
		
#if PVCMT_LIN_MODE		
		if(LIN_startFlag)
#endif			
		{
			if(ucMain_iTime8s < 160)
			{
				ucMain_iTime8s++;
			}else{
				ucMain_iTime8s = 170;
			}
		}
		
		
		if(read_flag)
		{
				findMax(PhaseA_Curr_buf,100);
				read_flag = 0;
				head = 0;
		}
		
		if(blockingLowerDutyFlag)
		{
			speed_index = 0;
			blockingLowerDutyFlag = 0;
			findMinMaxofSpeed(ActSpeedArr,10);
			diffinRPM_minMAX = maxSpeed - minSpeed;
		}
		
      for(diagnosIndx =0U;diagnosIndx <7U; diagnosIndx++ ){
        fPtr_Diagnostic[diagnosIndx]();
      }

#if PVCMT_PWM_AND_LIN_MODE		
    setGlitchTimer_LINorPWM(RESET);	
#endif		
  }
  
	if(ucMain_iTime100ms >= 20)
	{
    ucMain_iTime100ms = RESET;
#if PVCMT_LIN_MODE			
		//pfc_calculate_rms_current();
#endif				
		
	}
	
	
	
	
  if(ucMain_iTime450ms >= FOURHUNDERFIFTY_MS_TIMER)
  {  
			calculate_current();
    /* speedInfoPercent = (getActMotorRPM()-725)/47.5; */
    setSpeedInfoPercent(getActMotorRPM());
    ucMain_iTime450ms = RESET;
#if PVCMT_PWM_MODE_ONLY		
		cal_PWMsignal_Err();
#endif 		
#if PVCMT_LIN_MODE		
		set_LINframeStatus();
#endif			
		if(emergnecy_run_flag)
			duty_percent = 50;
		if(!LIN_postRUN_ProcessDone || emergnecy_run_flag)
		{
			cal_RPMfromDutyLINPWM();
		}
		
    fPtr_stateMachine[getMotorState()]();
		//Phase_Curr_finalVaue = findMax_ActaulCurrent(Phase_Actual_Curr_buff,8);
		
		
	}
  
  /* 1s Time Base */
  if(ucMain_iTime1s>=ONE_SEC_TIMER)
  {	
		ucMain_iTime1s= RESET;
		ucMain_iTime20s++;
		overcurrShrtCKT = 0;
		
		//curr_acutal= 0.6463*Emo_currentFromPower;
		//curr_acutal= 0.6463*Emo_currentFromPower;
	
		
#if PVCMT_LIN_MODE			
		
		//actualcurr_LIN =((((Phase_Curr_finalVaue + 1642)  - 1645.3)/493.29)*10);
		//actualcurr_LIN = actualcurr_LIN/2.7;
		//actualcurr_LIN = (actualcurr_LIN >> 1)+1;
		
		actualcurr_LIN = (((uint16)(system_curr+1))>>1);
		if(actualcurr_LIN == 0)
			actualcurr_LIN = 1;
#endif

		
			/*EMERGENCY RUN SET*/
			emergnecy_run_counter++;
			if((emergnecy_run_counter >=4) &&(emergnecy_run_flag == 0))
			{	
					emergnecy_run_flag = 1;
					emergnecy_run_counter = 0;
					LIN_postRUN_ProcessDone = 0;
					LIN_frame.LIN_postRUN_req = 0;
					setPumpState(PUMP_ACTIVE_MODE);
					setMotorState(RUN_STATE);
					//Main_lStartMotor();
					
			}
			
#if POSTRUN_ACTIVE			
		if(LIN_frame.LIN_postRUN_req >=1 && LIN_frame.LIN_postRUN_req <=6 && (!LIN_postRUN_ProcessDone))
			LIN_postRUN_counter++;
		else
			LIN_postRUN_counter = 0;
		
		if(!LIN_postRUN_ProcessDone)
		{
					switch(LIN_frame.LIN_postRUN_req)
					{
						case 1:
						{
							if(LIN_postRUN_counter >= 5)
							{
								LIN_postRUN_ProcessDone = 1;
								LIN_frame.LIN_postRUN_req = 7;
								setMotorState(STANDBY_STATE);		
							}
						}
						break;
						case 2 :
						{
							if(LIN_postRUN_counter >= 10)
							{
								LIN_postRUN_ProcessDone = 1;
								LIN_frame.LIN_postRUN_req = 7;
								setMotorState(STANDBY_STATE);		
							}
							
						}
						break;	
						case 3 :
						{
							if(LIN_postRUN_counter >= 5)
							{
								LIN_postRUN_ProcessDone = 1;
								LIN_frame.LIN_postRUN_req = 7;
								setMotorState(STANDBY_STATE);		
							}
							
						}
						break;
						case 4 :
						{
							if(LIN_postRUN_counter >= 10)
							{
								LIN_postRUN_ProcessDone = 1;
								LIN_frame.LIN_postRUN_req = 7;
								setMotorState(STANDBY_STATE);		
							}
							
						}
						break;		
						case 5 :
						{
							if(LIN_postRUN_counter >= 5)
							{
								LIN_postRUN_ProcessDone = 1;
								LIN_frame.LIN_postRUN_req = 7;
								setMotorState(STANDBY_STATE);		
							}
						}
						break;
						case 6 :
						{
							if(LIN_postRUN_counter >= 10)
							{
								LIN_postRUN_ProcessDone = 1;
								LIN_frame.LIN_postRUN_req = 7;
								setMotorState(STANDBY_STATE);		
								Main_lStopMotor();			
							}
						}
						break;	
						default: 
						{
							LIN_postRUN_counter = 0;
						}
					}
		}
#endif		

		
//		PORT_P02_Output_Toggle_Set();
//		/*ENTER IN SLEEP MODE*/
//		if(LIN_postRUN_ProcessDone)
//		{
//			SleepModeCounter++;
//			if(SleepModeCounter >= 10)
//			{
//				LIN_postRUN_ProcessDone = 0;
//				SleepModeCounter = 0;
//				setMotorState(STANDBY_STATE);
//				setPumpState(PUMP_ACTIVE_MODE);
//				SCU_EnterSleepMode();			
//			}
//		}

		
//    if (getFSensePeriod_us() != (uint32)RESET) {
//      Flow_LPM = (float32)(200000u / getFSensePeriod_us());
//    } else {
//      /* Handle the division by zero error */         
//    }

#if PVCMT_PWM_AND_LIN_MODE    
    if(get_rdLIN_signalStatus())
    {
      ucMain_iTime5s++;
      if(ucMain_iTime5s > FIVE_SEC_PWM_TIMER)
      {
        ucMain_iTime5s = RESET;
        set_rdLIN_signalStatus(RESET);
        set_rdPWM_signalStatus(SET);
      }
    }
#endif
  }
}

                           
void vMain_BootloaderMode(void)
{
	uint8 NVM_Error;
	uint8 bootmodearray[5] = {0,0,0,0,1};
	
  PORT_ChangePin(SET, PORT_ACTION_CLEAR);		
  if (l_flg_tst_RefSpeed())
  {
    if(l_u16_rd_Req_MODE())
    {
      l_flg_clr_RefSpeed();
      ucMain_iTime5s = RESET;
      setMotorState(STANDBY_STATE);
        setPumpState(PUMP_BOOTLOADER_MODE);
      Main_lStopMotor();
			
//			NVM_Error = USER_ERASEPG((uint32*)READ_MODE_ADD, 0);
//			NVM_Error =  ProgramPage(READ_MODE_ADD, bootmodearray, 0, 0, 0);
      l_u16_wr_StatusFrame(1,1,1,23,4,5,1,0);
    }
  }
  
  if(ucMain_iTime1ms)
  {
    ucMain_iTime1ms = 0;
//    if(get_rdLIN_signalStatus())
//    {
//      ucMain_iTime5s++;
//      if(ucMain_iTime5s > FIVE_SEC_LIN_TIMER)
//      {
//        ucMain_iTime5s = RESET;
//        set_rdLIN_signalStatus(RESET);
//        set_rdPWM_signalStatus(SET);
//        setMotorState(RUN_STATE);
//        setPumpState(PUMP_ACTIVE_MODE);
//      }
//    }
  }			
  
}

void Main_lStartMotor(void)
{
  Emo_StartMotor((uint32)1u);
}


void Main_lStopMotor(void)
{
  uint32 Error;
  Error = Emo_StopMotor();
  
  if (Error != EMO_ERROR_NONE)
  {
    
  }
}

uint32 calculate_rms(const sint16 buffer[], uint8 buffer_size) {
  uint32_t sum = (uint32_t)0;
  int32_t squared_value;
  uint8 local_i;
  /*
  for (local_i = 0U; local_i < buffer_size; local_i++) {
    sum = sum + (uint32_t)(buffer[local_i] * buffer[local_i]);
  } 
 */ 
  for (local_i = 0U; local_i < buffer_size; local_i++) {
   squared_value = (int32_t)buffer[local_i] * (int32_t)buffer[local_i];
    sum = sum + (uint32_t)squared_value;
  }

  if(sum > 0U)
  {
    return (uint32_t)sqrt(sum / buffer_size);
  }
  else
  {
    return 0U;
  }
}

uint8_t getPumpState(void)
{
  return Pump_State;
}

void setPumpState(uint8_t pumpstate)
{
  Pump_State = pumpstate;
}

uint8_t getMotorState(void)
{
  return MotorState_SM;
}

void setMotorState(uint8_t motorstate)
{
  MotorState_SM = motorstate;
	switch(motorstate)
	{
//		case RUN_STATE:
//		{
//			vMainRun();
//		}
//		break;
//		
//		case STANDBY_STATE :
//		{
//			 vMainStandby();
//			
//		}
//		break;
//		
//		default: 
//		{
//			
//		}
	}
}

void setFSensePeriod_us(uint32 flowSensePrdUsec)
{
  FS_period_us = flowSensePrdUsec;
}

uint32 getFSensePeriod_us(void)
{
  return FS_period_us;
}

void setRefMotorRPM(sint16 motorrpm)
{
  set_SpeedRPM = motorrpm;
}

sint16 getRefMotorRPM(void)
{
  return set_SpeedRPM;
}

sint16 getActMotorRPM(void)
{
  return get_SpeedRPM;
}

void setEstimatedRefCurr(sint16 RefRPM)
{
  /*estimated_currCount = 0.144*RefRPM+1600.3;*/
  estimated_currCount = (uint16)((float32)(0.144f * (float32)RefRPM + 1600.3f));
}

 
uint16 getEstimatedRefCurr(void)
{
  return estimated_currCount;
}

void setEstimatedDryRunCurr(sint16 RefRPM)
{
  /*estimatedDryRunCurr = (0.0176*RefRPM+1685.7);*/
  estimatedDryRunCurr = (uint16)((float32)(0.0176*(float32)RefRPM+1685.7));
}
 
uint16 getEstimatedDryRunCurr(void)
{
  return estimatedDryRunCurr;
}

void setSpeedInfoPercent(sint16 ActRPM)
{
  /*  speedInfoPercent = (ActRPM-725)/47.5;  
  690 = 2^15/47.5
  32768 = 2<<15*/
  
	speedInfoPercent = (uint8)(((ActRPM - MIN_RPM)*(MAX_DUTY - MIN_DUTY)/(MAX_RPM - MIN_RPM))+ MIN_DUTY); 
}

uint8_t getSpeedInfoPercent(void)
{
    return speedInfoPercent;
}


void findMinMaxofSpeed(sint16 arr[], uint8 size) {
	uint8 i;
    if (size <= 0) {
        // Handle the case where the array is empty or has a negative size.
      //  return -1; // You can choose an appropriate error value.
    }
     maxSpeed = minSpeed = arr[0]; // Assume the first element is the maximum.

    for (i = 1; i < size; i++) {
        if (arr[i] < minSpeed) {
            minSpeed = arr[i];
        }
				if (arr[i] > maxSpeed) {
            maxSpeed = arr[i];
        }
    }
}

void cal_RPMfromDutyLINPWM(void)
{ 
	uint32_t tempRPM=0;	
	if(PWM_md_set_Flg && (!Error_flag_t.DryRun_error) && (!Error_flag_t.Stall_error) && (!Error_flag_t.OverTemp_error) &&  (!Error_flag_t.Supply_error)  && (!Error_flag_t.OverCurr_error) && (!Error_flag_t.Driver_fault) && (!Error_flag_t.No_PWMSingal_error) && (!Error_flag_t.PWMSignal_NotinRange_error) &&(!Error_flag_t.UnderTemp_error))
    {
			if((duty_percent < MIN_START_THRESHOLD_DUTY_7HZ) && (ucMain_iTime8s <= 160) && (duty_percent > MIN_DUTYCYC_7HZ ))
			{
				setRefMotorRPM(SCANNING_DRYRUN_RPM); 
				setMotorState(RUN_STATE);
				PowerON_dryrunTest8Secflag = true;
				Error_flag_t.PWM_DutyLess_error = false;
			}
			else
			{
				PowerON_dryrunTest8Secflag = false;
				if((duty_percent > MIN_DUTYCYC_7HZ) && (duty_percent < MAX_DUTYCYC_7HZ))
				{
					if(OffSideHysterFlag)
					{
						if(duty_percent >= LOWER_ON_DUTYCYC_7HZ )
						{
							lowSideHysterFlag = SET;
							//tempRPM =((uint32_t)64*duty_percent+240); //6000RPM /* NEW FORMULA for 15-90% */
							tempRPM = ((MIN_RPM+((MAX_RPM - MIN_RPM)/(MAX_DUTY - MIN_DUTY))*(duty_percent- MIN_DUTY))); //6000RPM /* NEW FORMULA for 15-90% */
							setRefMotorRPM((sint16)(tempRPM )); 
							setMotorState(RUN_STATE);
							Error_flag_t.PWM_DutyLess_error = false;
						}
					}
					else{						  
						//tempRPM =((uint32_t)64*duty_percent+240); //6000RPM /* NEW FORMULA for 15-90% */
						  tempRPM = ((MIN_RPM+((MAX_RPM - MIN_RPM)/(MAX_DUTY - MIN_DUTY))*(duty_percent- MIN_DUTY))); //6000RPM /* NEW FORMULA for 15-90% */
						setRefMotorRPM((sint16)(tempRPM ));  
						setMotorState(RUN_STATE);
						Error_flag_t.PWM_DutyLess_error = false;
					}
					
				}
				else if(duty_percent == 0)
				{				
					OffSideHysterFlag = SET;
					setRefMotorRPM((sint16)RESET);  
					setMotorState(STANDBY_STATE);
					ucMain_iTime8s =0;
					Error_flag_t.PWM_DutyLess_error = true;
				}
				else if(duty_percent >= MAX_DUTYCYC_7HZ )
				{
					lowSideHysterFlag = 1;
					highSideHysterFlag = 1;
					setRefMotorRPM(MAX_RPM);
					setMotorState(RUN_STATE);
					Error_flag_t.PWM_DutyLess_error = false;
				}
				else if(duty_percent <= MIN_DUTYCYC_7HZ)
				{
					lowSideHysterFlag = 1;
					highSideHysterFlag = 1;
					setRefMotorRPM(MIN_RPM);
					setMotorState(RUN_STATE);
					Error_flag_t.PWM_DutyLess_error = false;
				}
				else {
       __NOP();       
      }
			} 
    }	
}
void cal_PWMsignal_Err(void)
{
		uint8 tempDutypercent = 0;
		if(prv_timeroverflow == 0)
		{
			//high freq
				if((input_PWM_Per >  UPPER_7HZ_PWM) && (input_PWM_Per > capDC) && rd_PWM_insideWhile >=2 && (prv_timeroverflow == 0) )
				{			 
					rd_PWM_insideWhile = 0;
					dutyIC_Counter = RESET;
					tempDutypercent = (uint8_t)(capDC*100u/input_PWM_Per);
#if INVERTING_PWM_SINGAL_INOUT
					duty_percent = 100 - tempDutypercent;
#else 
					duty_percent = (tempDutypercent + 1);
#endif										
					Error_flag_t.PWMSignal_NotinRange_error = false;
					Error_flag_t.No_PWMSingal_error = false;
				}
				else if((input_PWM_Per < UPPER_7HZ_PWM) && rd_PWM_insideWhile >=2  )
				{
					Error_flag_t.PWMSignal_NotinRange_error = true;
				}
		}
		else if(prv_timeroverflow == 1)
		{
			//less freq
			if((input_PWM_Per < 12850)  && rd_PWM_insideWhile >=2 && (prv_timeroverflow ==1) ) // frequecy is less then 4 Hz
			{
				rd_PWM_insideWhile = 0;
				dutyIC_Counter = RESET;
				tempDutypercent = (uint8_t)(capDC*100u/(input_PWM_Per+ 65534));
#if INVERTING_PWM_SINGAL_INOUT
					duty_percent = 100 - tempDutypercent;
#else 
				duty_percent = (tempDutypercent + 1);
#endif
				Error_flag_t.PWMSignal_NotinRange_error = false;
				Error_flag_t.No_PWMSingal_error = false;
			}
			else if((input_PWM_Per > LOWER_7HZ_PWM || (prv_timeroverflow >=1)) && rd_PWM_insideWhile >=2 )
			{
				Error_flag_t.PWMSignal_NotinRange_error = true;
			}
			
		}
		else if(prv_timeroverflow > 1)
		{
				Error_flag_t.PWMSignal_NotinRange_error = true;
		}
}

void set_LINframeStatus(void)
{
		uint8_t EWP_Actual_Value_Perc;
		if(Emo_Ctrl.ActSpeed != 0)
		{ 
			//EWP_Actual_Value_Perc = (((Emo_Ctrl.ActSpeed)) - 200)/56;   //@5900RPM : 25% -100%  =((45333*E5+1366700)/1000)
			EWP_Actual_Value_Perc = getSpeedInfoPercent();
			EWP_Actual_Value_Perc  = (EWP_Actual_Value_Perc/LIN_CMD_RAW_FACTOR);
			
			if(EWP_Actual_Value_Perc >= 254){
				LIN_frame.Lin_Act_Spd_pcnt = 254;
			}else if(Emo_Ctrl.RefSpeed == 0){
			 LIN_frame.Lin_Act_Spd_pcnt = 0;
			}else{
			 LIN_frame.Lin_Act_Spd_pcnt = EWP_Actual_Value_Perc;
			}
			
			if(Emo_Ctrl.RefSpeed == 0)
			{
				LIN_frame.Lin_Act_Spd_pcnt = 0;
			}
			
			LIN_frame.Lin_Curr = actualcurr_LIN;
			LIN_frame.Lin_target_Spd_pcnt = EWP_Target_Value_Perc;//(duty_percent)/LIN_CMD_RAW_FACTOR;
		}
		else
		{
			LIN_frame.Lin_Act_Spd_pcnt= 0;
		}
		
		  /* LIN Diagnostics */
		LIN_frame.Lin_OverTemp_err = Error_flag_t.OverTemp_error;
		LIN_frame.Lin_supply_err = Error_flag_t.Supply_error;
		LIN_frame.Lin_RPM_status = Error_flag_t.UnderSpeed_error;
		LIN_frame.Lin_electric_err = Error_flag_t.Driver_fault;
		LIN_frame.LIN_soft_Ver = 1;
		LIN_frame.LIN_Supplier = 7;
    ucMain_LIN_motor_status_DB5 = ((LIN_frame.Lin_Power_status<<0) | (LIN_frame.Lin_RPM_status<<2) | (LIN_frame.Lin_OverTemp_err<<6));
		ucMain_LIN_motor_status_DB6 = ((LIN_frame.Lin_OverCurr_err<<0) | (LIN_frame.Lin_DryRun_err<<2) | (LIN_frame.Lin_supply_err<< 4) | (LIN_frame.Lin_blocking_err<<6));
    ucMain_LIN_motor_status_DB7 = ((LIN_frame.Lin_electric_err<<0) | (LIN_frame.LIN_soft_Ver<<4) | (LIN_frame.Lin_Response_err<<7));
}

uint32_t calculate_sqrt(uint32_t value, uint32_t initial_guess)
{
	uint8_t i = 0;
	uint32_t Xn = initial_guess, tmp_val = 0;

	// If initial guess is not provided, we will try to guess the nearest approximation using bit shifting method
	tmp_val = value;

	// We need to find the first approximation value for X0 so that we can find the nearest root with minimum iterations.
	// For that we will find the position of the MSB in the current input number

	if(Xn == 0)
	{
		for(i = 0; i < 32; i++)
		{
			if(tmp_val != 0)
			{
				tmp_val = tmp_val >> 1;
			}
			else
			{
				break;
			}
		}

		// We will now assume X0 as
		//
		// 					value
		// 					_____
		//	X0 = 		 MSB
		//					_____
		//						2
		//

		Xn = (value >> (i >> 1));
		if(Xn == 0)
		{
			Xn = 1;
		}
		// Calculate the nth order value of Xn using Newton Raphson Method
		for(i = 0; i < 2; i++)
		{
			Xn = (Xn + (value / Xn)) >> 1;
		}
	}
	else
	{
		// Calculate using 1 step newton raphson method
		Xn = (Xn + (value / Xn)) >> 1;
	}
	return Xn;
}


void pfc_calculate_rms_current(void)
{
	sint16 current_R0mioffs;
	static uint32_t square_sum_current = 0;
	static uint8_t index;
	
	square_sum_current -= (square_sum_current >> 9);
	square_sum_current += R0mioffs * R0mioffs;
	square_sum_current = square_sum_current >> 9;
	current_R0mioffs = calculate_sqrt(square_sum_current, R0mioffs);
	
	Phase_Actual_Curr_buff[index++] = current_R0mioffs;
	if(index>=8)
		index = 0;
		
	
}
sint16 findMax_ActaulCurrent(sint16 arr[], uint8 size) {
	uint8 i;
	sint16 tempcurrent;
	
    if (size <= 0) {
        // Handle the case where the array is empty or has a negative size.
      //  return -1; // You can choose an appropriate error value.
    }

     tempcurrent = arr[0]; // Assume the first element is the maximum.

    for (i = 1; i < size; i++) {
        if (arr[i] > tempcurrent) {
            // If the current element is greater than the current maximum,
            // update the maximum value.
            tempcurrent = arr[i];
        }
    }
		
		return tempcurrent;
}


uint32_t temp_power;
void calculate_current(void)
{
		sint32 temp,test2;
	if((duty_percent == 0) || (getMotorState())){
		system_curr = 0;
	}
	else{
		temp = ((Real_Id*Real_Vd + Imag_Iq*Imag_Vq)*3)*10/CURRENT_SCALING_FACTOR;
		test2 = temp*1000/ADC2_VS_Result_mV();
		system_curr = temp*10/ADC2_VS_Result_mV();
		temp_power = (system_curr*ADC2_VS_Result_mV())/1000;
	}
		
}





