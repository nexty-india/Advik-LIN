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
** DM           Rohit Rawat			                                              **
*******************************************************************************/

/*******************************************************************************
**                          Revision Control History                          **
********************************************************************************
** V1.0.0: 2023-03-17, DM:   Initial version                                  **
*******************************************************************************/


#include "tle_device.h"
#include <int.h>
#include "linmain.h"
#include "genLinConfig.h"
#include "lin_driver_api.h"
#include "Mat.h"
#include "Emo_RAM.h"
#include "Emo.h"

#include <math.h>

#include "Diagnostics.h"


LIN_frame_t LIN_frame;

bool errorFlag = 0;
uint8_t errorInfoPWM;
uint16 uiMain_iSupplyADC;

extern error_t Error_flag_t;
extern uint8 duty_percent;
extern sint16 debug_PhaseA,debug_PhaseB,debug_PhaseC;
extern uint16 final_currCount;
extern sint16 DryrunPhaseCount;
extern volatile bool PowerON_dryrunTest8Secflag;

extern uint16 diffinRPM_minMAX;
extern uint8 system_curr;
extern uint32_t temp_power;

extern sint16 Phase_Curr_finalVaue;

uint16 blockDiagnosStart = 0;
volatile bool Derating_flag_start=0;


sint16 tempSpeedFreq; //TODO : it is local use
uint16 timeIn_Ms;
void StatusOut(void)
{
#if PVCMT_PWM_MODE_ONLY	
  if(errorFlag)
  {
    if(getStatusOutTimer() < ((uint16_t)errorInfoPWM * 4U))  //High side of controller and low side of interface CKT
    {
      setPwmCap_flag(1);
      PORT_ChangePin((uint8_t)1, PORT_ACTION_CLEAR);
    }
    else if(getStatusOutTimer() < ((uint16_t)ERROR_INFO_PWM)) 
    {
      setPwmCap_flag(0);
      PORT_ChangePin((uint8_t)1, PORT_ACTION_SET);
			timeroverflow= 0;
    }
    else
    {
      __NOP();
    }
    
    if(getStatusOutTimer() >= ((uint16_t)ERROR_INFO_PWM))
    {
      setStatusOutTimer((uint16_t)0);
    }
  }
	else if(Error_flag_t.PWM_DutyLess_error)
	{
      setPwmCap_flag(1);	
      PORT_ChangePin((uint8_t)1, PORT_ACTION_CLEAR);			/* time to read PWM */
	}
  else
  {
    if(getStatusOutTimer() < ((uint16_t)getSpeedInfoPercent() * 40U))
    {
      setPwmCap_flag(1);	
      PORT_ChangePin((uint8_t)1, PORT_ACTION_CLEAR);			/* time to read PWM */
    }
    else
    {
      setPwmCap_flag(0);				                				
      PORT_ChangePin((uint8_t)1, PORT_ACTION_SET);				/* SET PWM High */
			timeroverflow= 0;
    }
    /* else if(StatusOutTimer < SPEED_INFO_PWM)
    {
    PORT_ChangePin(1, PORT_ACTION_CLEAR);
		}
    */
    if(getStatusOutTimer() >= ((uint16_t)SPEED_INFO_PWM))
    {
      setStatusOutTimer((uint16_t)0);
    }
  }        
#endif	
}




void vDiagnostic_out(void)
{  
	
#if PVCMT_LIN_MODE
	/* LIN Diagnostics */
  LIN_frame.Lin_OverTemp_err = Error_flag_t.OverTemp_error || Error_flag_t.UnderTemp_error;
  LIN_frame.Lin_supply_err = Error_flag_t.Supply_error;
  LIN_frame.Lin_RPM_status = Error_flag_t.UnderSpeed_error;
	LIN_frame.Lin_DryRun_err = Error_flag_t.DryRun_error;
  LIN_frame.Lin_blocking_err = Error_flag_t.Stall_error;
  LIN_frame.Lin_electric_err = Error_flag_t.Driver_fault;
  LIN_frame.Lin_OverCurr_err = Error_flag_t.OverCurr_error;
#endif	
#if PVCMT_PWM_MODE_ONLY
	static uint8_t tempcounter = 0; //using this counter for startup time abnormal output PWM when no duty   
  /* PWM Diagnostics */
  if(Error_flag_t.DryRun_error){	/* 40% */
    errorInfoPWM = (uint16_t)DRYRUN_ERROR_PWM;
    errorFlag = true;
  }
  else if(Error_flag_t.Stall_error){    /* 70% */
    errorInfoPWM = (uint16_t)STALL_ERROR_PWM;
    errorFlag = true;
  }
  else if(Error_flag_t.OverTemp_error){ /* 60%  */
    errorInfoPWM = (uint16_t)OVERTEMP_ERROR_PWM;
    errorFlag = true;
  }
  else if(Error_flag_t.OverVolt_error){ /*20%  */
    errorInfoPWM = (uint16_t)OVERVOLT_ERROR_PWM;
    errorFlag = true;
  }
  else if(Error_flag_t.UnderVolt_error){ /*30% */
    errorInfoPWM = (uint16_t)UNDERVOLT_ERROR_PWM;
    errorFlag = true;
  }
  else if(Error_flag_t.Driver_fault){	/*80%  */
    errorInfoPWM = (uint16_t)DRIVERFAULT_ERROR_PWM;
    errorFlag = true;
  }
  else if(Error_flag_t.OverCurr_error){ /*10%  */
    errorInfoPWM = (uint16_t)OVERCURR_ERROR_PWM;
    errorFlag = true;
  }
  else if(Error_flag_t.UnderSpeed_error){ /*50%  */
    errorInfoPWM = (uint16_t)UNDERSPEED_ERROR_PWM;
    errorFlag = true;
  }
  else{
    errorFlag = false;
    errorInfoPWM = (uint16_t)RESET;
  }
#endif	
}





/*Used to check Internal Temperature */


int16_t Temp_inDegree = 0U;
uint16_t overTemp10SecONTimer = 1;
uint16_t overTemp10SecOFFTimer = 1;
void vMain_iCheckInternal_Temperature(void)
{    
sint16 setRPM_temp;
#if TEMP_DETECTION											
	int16_t tempInt;
 // uiMain_iTemperatureADC = ADC2_GetChResult(9U);
		
		tempInt = ADC2_Temp_Result_C();
    Temp_inDegree = (int16_t)(tempInt);
#if PVCMT_LIN_MODE    		
    LIN_frame.Lin_IC_Temp = (uint8_t)(Temp_inDegree + LIN_TEMPRATURE_OFFSET);
#endif 
  if((!Error_flag_t.Driver_fault) && (!Error_flag_t.DryRun_error) && (!Error_flag_t.OverCurr_error) && (!Error_flag_t.Supply_error) && (!Error_flag_t.Stall_error))
  {

#if TEMP_DERATING_DETECTION		
		if(Temp_inDegree > DERATE_RPM_TEMP)
		{
			overTemp10SecONTimer++;
			if(overTemp10SecONTimer > 200)
			{				
				overTemp10SecONTimer = 1;
				overTemp10SecOFFTimer = 1;
				Derating_flag_start = 1;
				Error_flag_t.OverTemp_error = true;
				setRPM_temp = ((MIN_RPM+((MAX_RPM - MIN_RPM)/(MAX_DUTY - MIN_DUTY))*(duty_percent- MIN_DUTY))) - (500*(Temp_inDegree - DERATE_RPM_TEMP));
				if(setRPM_temp <=1500)
				{
					setRPM_temp = 1500;
				}
				setRefMotorRPM(setRPM_temp);
			}
		}
		else if(Temp_inDegree < (DERATE_RPM_TEMP-10))
		{
			overTemp10SecOFFTimer++;
			if(overTemp10SecOFFTimer > 200)
			{
				overTemp10SecONTimer= 1;
				overTemp10SecOFFTimer = 1;
				Derating_flag_start = 0;
				Error_flag_t.OverTemp_error = false;
				setRPM_temp = ((MIN_RPM+((MAX_RPM - MIN_RPM)/(MAX_DUTY - MIN_DUTY))*(duty_percent- MIN_DUTY)));
				if(setRPM_temp <=1500)
				{
					setRPM_temp = 1500;
				}
				setRefMotorRPM(setRPM_temp);
			}
		}
#endif
		
    //if (Temp_inDegree >= UPPER_DERATE_TEMP)
    {
      /* Derate the Pump */
      //Error_flag_t.OverTemp_error = true;
      if (Temp_inDegree >= UPPER_CUTOFF_TEMP)
      {
					overTemp10SecONTimer++;
					if(overTemp10SecONTimer > 200)
					{				
						overTemp10SecONTimer = 1;
						overTemp10SecOFFTimer = 1;
						setMotorState(STANDBY_STATE);
						Error_flag_t.OverTemp_error = true;
					}
      }
    }
    
    if (Error_flag_t.OverTemp_error == true)
    {
      if (Temp_inDegree < UPPER_RECOVERY_TEMP)
      {
					overTemp10SecONTimer++;
					if(overTemp10SecONTimer > 200)
					{
						overTemp10SecONTimer= 1;
						overTemp10SecOFFTimer = 1;
						setMotorState(RUN_STATE);
						Error_flag_t.OverTemp_error = false;
					}
      }
			else 
			{
				
			}
    }
		
		
		if(Temp_inDegree <= LOWER_CUTOFF_TEMP)
		{
			setMotorState(STANDBY_STATE);
			Error_flag_t.UnderTemp_error = true;
		}
		
		if(Error_flag_t.UnderTemp_error == true)
		{
			if(Temp_inDegree > LOWER_RECOVERY_TEMP)
			{
				 setMotorState(RUN_STATE);
				 Error_flag_t.UnderTemp_error = false;
			}
		}
  }
#endif
}



volatile uint16_t phaseCurrent = 1900U;
//uint16_t dryrunMaxCurrcountArr_8V[9] = {35, 39, 59, 67, 83, 99, 107, 151, 159};
//uint16_t dryrunMaxCurrcountArr_13V5[9] = {39, 43, 63, 71, 83, 107, 115, 170, 155};
//uint16_t dryrunMaxCurrcountArr_18V[9] = {43, 47, 59, 71, 83, 103, 123, 147, 139};
//uint16_t dryrunMaxCurrcountArr_PVCMT[9] = {50, 59, 69, 77, 93, 109, 130, 160, 170};  //10mOhm @4400RPM //not optimized 
//uint16_t dryrunMaxCurrcountArr_PVCMT[9] = {50, 52, 56, 64, 76, 80, 96, 104, 108};    //5mOhm @4400RPM 
//uint16_t dryrunMaxCurrcountArr_PVCMT[9] = {50, 52, 63, 75, 86, 97, 109, 120, 126};    //5mOhm @5480RPM 
uint16_t dryrunMaxCurrcountArr_PVCMT[9] = {41, 45, 44, 51, 72, 89, 97, 109, 133};    //10mOhm @5480RPM @4400RPM
uint8_t dutyindex = 0;
void vCheck_DryRun(void)
{ 
#if DRYRUN_DETECTION
  if((!Error_flag_t.Driver_fault) && (!Error_flag_t.OverTemp_error) &&(!Error_flag_t.UnderTemp_error) && (!Error_flag_t.OverCurr_error) && (!Error_flag_t.Supply_error) && (!Error_flag_t.Stall_error))
  {
    static uint8_t dryrunTimer;
    static uint16_t dryrun10SecONTimer;
    static uint16_t dryrun10SecOFFTimer;
    static uint8_t  dryrunTimes = 0;
    static uint8_t  dryrunRecoverCounter = 0;
    
    if((!Error_flag_t.Driver_fault) && (!Error_flag_t.Supply_error))
    {
      if(Error_flag_t.DryRun_error)
      {
        /* run motor for 5 Sec ON and 5 Sec OFF & check if phase current greater then dryrun current for 3 Sec and set motor at MAX speed */
        dryrun10SecOFFTimer++;
        setRefMotorRPM(MAX_RPM>>1);
        if(dryrun10SecOFFTimer < DRYRUN_OFFSEC_TIMER)  /* 20 Sec OFF*/
        {
          setMotorState(STANDBY_STATE);
        }
        else
        {
          dryrun10SecONTimer++;
          setMotorState(RUN_STATE);
          
          if(dryrun10SecONTimer > DRYRUN_ONSEC_TIMER)   /* 3 Sec ON */
          {
            setMotorState(STANDBY_STATE);
            dryrun10SecONTimer = RESET;
            dryrun10SecOFFTimer = RESET;
            dryrunRecoverCounter = RESET;
            dryrunTimes++;
          }
          

					if(DryrunPhaseCount > DRYRUN_PH_CURR_COUNT_THRESHOLD)
          {
            dryrunRecoverCounter++;
            if(dryrunRecoverCounter > DRYRUN_3SEC_TIMER) /* Check for 3 Sec */
            {
              dryrunRecoverCounter = RESET;
              Error_flag_t.DryRun_error = false;
            }
          }
        }
//				NA for this case						
//        if(dryrunTimes == DRYRUN_RETRY_TIMES)
//        {
//          dryrun10SecONTimer = RESET;
//          dryrun10SecOFFTimer = RESET;
//          setMotorState(STANDBY_STATE);
//        }
				
      }
      else 
      {
        if(getMotorState() != STANDBY_STATE)
        {
					if(PowerON_dryrunTest8Secflag)
					{
							if(DryrunPhaseCount < 70)  //phase current threshold
							{
								dryrunTimer++;
								if(dryrunTimer > DRYRUN_DETECT_TIMER)  /* wait for 3 Sec */
								{
									/* STAND BY MODE ACTIVE */
									dryrunTimer = RESET;
									Error_flag_t.DryRun_error = true;
									setMotorState(STANDBY_STATE);
								}
							}
							else
							{
								if(dryrunTimer == RESET){
									dryrunTimer = SET;
								}							
								dryrunTimer--;
							}
					}
					else
					{
								if((duty_percent > 30) && (duty_percent < 85))
								{
										dutyindex = duty_percent/10;
										if(DryrunPhaseCount < dryrunMaxCurrcountArr_PVCMT[dutyindex])
										{
											dryrunTimer++;
											if(dryrunTimer > DRYRUN_DETECT_TIMER)  /* wait for 3 Sec */
											{
												/* STAND BY MODE ACTIVE */
												dryrunTimer = RESET;
												Error_flag_t.DryRun_error = true;
												setMotorState(STANDBY_STATE);
											}
										}
										else
										{
											if(dryrunTimer == RESET){
												dryrunTimer = SET;
											}							
											dryrunTimer--;
										}
								}
								else if((duty_percent == 0) || duty_percent >= 85 )
								{
										if(DryrunPhaseCount < dryrunMaxCurrcountArr_PVCMT[8])
										{
											dryrunTimer++;
											if(dryrunTimer > DRYRUN_DETECT_TIMER)  /* wait for 3 Sec */
											{
												/* STAND BY MODE ACTIVE */
												dryrunTimer = RESET;
												Error_flag_t.DryRun_error = true;
												setMotorState(STANDBY_STATE);
											}
										}
										else
										{
											if(dryrunTimer == RESET){
												dryrunTimer = SET;
											}							
											dryrunTimer--;
										}
								}
					}
					
        }
      }	
    }
  }
#endif

}

void vCheck_blocking(void)
{
#if BLOCKING_DETECTION	
	static bool PUMP_OFF_flag;
	if(Emo_Status.MotorState != EMO_MOTOR_STATE_START && blockDiagnosStart > 3000 &&  uiMain_iSupplyADC > UNDERVOLTAGECUTTOFF_ADC)
	{		
		blockDiagnosStart = 3000;
		if((!Error_flag_t.Driver_fault) && (!Error_flag_t.DryRun_error) && (!Error_flag_t.OverCurr_error) && (!Error_flag_t.Supply_error) && (!Error_flag_t.OverTemp_error) &&(!Error_flag_t.UnderTemp_error))
		{
			static  uint16_t blockingTimer2Sec = 0; 
			static  uint16_t blockCounter_3Sec = 0;
			static  uint16_t blockTimer7Sec = 0;
			static  uint8_t  blockTimes = 0;
			static  uint8_t  blockRecoverCounter = 0;
			if(!PUMP_OFF_flag)
			{
				/* if(duty_percent > 12 && !Error_flag_t.Driver_fault) */
				if(!Error_flag_t.Driver_fault)
				{
					if(Error_flag_t.Stall_error)
					{
						blockTimer7Sec++;
						
						if(blockTimer7Sec < BLOCKING_7_5SEC_TIMER)
						{
							setMotorState(STANDBY_STATE);
						}
						else if(blockTimer7Sec <= BLOCKING_1_5SEC_TIMER && blockTimer7Sec >= BLOCKING_7_5SEC_TIMER)
						{
							//blockCounter_3Sec++;
							setMotorState(RUN_STATE);
							setRefMotorRPM(MAX_RPM>>1);
							/* Write condition here to overcome the error */
							if(getRefMotorRPM() > getActMotorRPM())
							{
								if((getRefMotorRPM() - getActMotorRPM()) < BLOCKING_REF_ACTSPEED_DIFF)  
								{
									blockRecoverCounter++;
									if(blockRecoverCounter >= BLOCKING_RECOVRY_1SEC_TIMER)   /*1 sec wait */
									{
										blockRecoverCounter = 0U;
										Error_flag_t.Stall_error = false;
									}
								}
							}
							else
							{
								if((getActMotorRPM() - getRefMotorRPM()) < BLOCKING_REF_ACTSPEED_DIFF)  
								{
									blockRecoverCounter++;
									if(blockRecoverCounter >= BLOCKING_RECOVRY_1SEC_TIMER)   /*1 sec wait */
									{
										blockRecoverCounter = 0U;
										Error_flag_t.Stall_error = false;
										blockTimes = 0;
									}
								}
							}
						}
						else if(blockTimer7Sec > BLOCKING_1_5SEC_TIMER)
						{
									setMotorState(STANDBY_STATE);
									//blockCounter_3Sec = 0U;
									blockTimer7Sec = 0U;
									blockRecoverCounter = 0U;
									blockTimes++;
						}
						
						if(blockTimes == BLOCKING_RETRY_TIMES)
						{
							blockTimes = 0U;
							blockTimer7Sec = 0U;
							PUMP_OFF_flag = 1;
							setMotorState(STANDBY_STATE);
						}
					}
					else
					{
						if(getMotorState() == RUN_STATE)
						{
							if(duty_percent > 30)
							{
								if(( diffinRPM_minMAX >200)) 
									{
										blockingTimer2Sec++;
										if(blockingTimer2Sec > BLOCKING_DETECT_TIMER)  /* 2 sec timer */
										{
											/*STANDBY MODE ACTIVE*/
											blockingTimer2Sec = 0U;
											Error_flag_t.Stall_error = true;
											setMotorState(STANDBY_STATE);
										} 
									}
									else
									{
												if(blockingTimer2Sec == RESET){
													blockingTimer2Sec = SET;
												}							
										blockingTimer2Sec--;
									}
							}
							
						}
					}   
				
				}
			}
		}
			
	}
#endif	
}


    uint16_t DriverFault10SecOFFTimer;
    uint8_t DriverFault10SecONTimer;
    uint8_t DriverFaultTimes;
		TBDRV_Off_Diag state3;

void vCheck_DriverFault(void)
{
	if((!Error_flag_t.Stall_error) && (!Error_flag_t.DryRun_error) && (!Error_flag_t.OverCurr_error)&&(!Error_flag_t.UnderTemp_error)  && (!Error_flag_t.Supply_error) && (!Error_flag_t.OverTemp_error) )
  {
//    static uint16_t DriverFault10SecOFFTimer;
//    static uint8_t DriverFault10SecONTimer;
//    static uint8_t DriverFaultTimes;
		
		 if(Error_flag_t.Driver_fault)
      {
				DriverFault10SecOFFTimer++;
        if(DriverFault10SecOFFTimer < DRIVERFAULT_OFFSEC_TIMER)  /* 20 Sec OFF*/
        {
          setMotorState(STANDBY_STATE);
        }
        else
        {
          //DriverFault10SecONTimer++;
          //if(DriverFault10SecONTimer > DRIVERFAULT_ONSEC_TIMER)   /* 3 Sec ON */
          {
						DriverFault10SecOFFTimer = RESET;
						//detection stretogy
						Emo_Init();
						setPumpState(PUMP_ACTIVE_MODE);
						setMotorState(RUN_STATE);
						BDRV_Clr_Sts(BDRV_IRQ_BITS);	
						 state3 = BDRV_Off_Diagnosis();
						DriverFaultTimes++;
						if ((BDRV_Diag_OpenLoad() == true) || (state3.GlobFailSts == true))
						{
							setPumpState(PUMP_ACTIVE_MODE);
							setMotorState(STANDBY_STATE);
							Error_flag_t.Driver_fault = true; 
							DriverFault10SecONTimer = RESET;
							DriverFault10SecOFFTimer = RESET;
							BDRV_Clr_Sts(BDRV_IRQ_BITS);	
						} 
						else
						{
							//DriverFaultTimes = 0;
							Error_flag_t.Driver_fault = false; 
						}
						

          }
        }
				
        if(DriverFaultTimes == DRIVERFAULT_RETRY_TIMES)
        {
					DriverFault10SecONTimer = RESET;
					DriverFault10SecOFFTimer = RESET;
          setMotorState(STANDBY_STATE);
        }
				
      }
			else
			{
				// Detection at run time
				
			}
		
	}
	
	
//////	if((!Error_flag_t.Stall_error) && (!Error_flag_t.DryRun_error) && (!Error_flag_t.OverCurr_error)&&(!Error_flag_t.UnderTemp_error)  && (!Error_flag_t.Supply_error) && (!Error_flag_t.OverTemp_error) )
//////  {
//////    static uint8_t DriverFaultTimer_PhB;
//////    static uint8_t DriverFaultTimer_PhA;
//////    static uint8_t DriverFaultTimer_PhC;
//////    static uint8_t DriverFaultRecoverCounter;
//////    
//////    if(debug_PhaseA < 0)
//////    {
//////      debug_PhaseA = - debug_PhaseA;
//////    }
//////    if(debug_PhaseB < 0)
//////    {
//////      debug_PhaseB = - debug_PhaseB;
//////    }
//////    if(debug_PhaseC < 0)
//////    {
//////      debug_PhaseC = - debug_PhaseC;
//////    }
//////    
//////    if((getMotorState() == RUN_STATE) && (!Error_flag_t.DryRun_error))
//////    {
//////      if(Error_flag_t.Driver_fault)
//////      {
//////        setMotorState(STANDBY_STATE);
//////        /*BDRV_Clr_Sts(LS1_DS | LS2_DS | LS3_DS | HS1_DS | HS2_DS | HS3_DS );
//////        Clear status flag for next interrupt occurence */
//////      }
//////      else
//////      {		
//////        if(debug_PhaseB  < DRIVERFLT_MIN_PHASECURR )	
//////        {
//////          DriverFaultTimer_PhB++;
//////          if(DriverFaultTimer_PhB > DRVIERFLT_DETECT_TIME)  /* 2 SEC*/
//////          {
//////            DriverFaultTimer_PhB = RESET;
//////            Error_flag_t.Driver_fault = true;
//////          }
//////        }
//////        else{
//////          if(DriverFaultTimer_PhB == 0U)
//////          {
//////            DriverFaultTimer_PhB = 1U;
//////          }
//////          DriverFaultTimer_PhB--;
//////        }
//////        
//////        
//////        if(debug_PhaseA  < DRIVERFLT_MIN_PHASECURR )	
//////        {
//////          DriverFaultTimer_PhA++;
//////          if(DriverFaultTimer_PhA > DRVIERFLT_DETECT_TIME)
//////          {
//////            DriverFaultTimer_PhA = RESET;
//////            Error_flag_t.Driver_fault = true;
//////          }
//////        }
//////        else{
//////          if(DriverFaultTimer_PhA == 0U)
//////          {
//////            DriverFaultTimer_PhA = 1U;
//////          }
//////          DriverFaultTimer_PhA--;
//////        }
//////        
//////        
//////        if(debug_PhaseC < DRIVERFLT_MIN_PHASECURR )	
//////        {
//////          DriverFaultTimer_PhC++;
//////          if(DriverFaultTimer_PhC > DRVIERFLT_DETECT_TIME)
//////          {
//////            DriverFaultTimer_PhC = RESET;
//////            Error_flag_t.Driver_fault = true;
//////          }
//////        }
//////        else{
//////          if(DriverFaultTimer_PhC == 0U)
//////          {
//////            DriverFaultTimer_PhC = 1U;
//////          }
//////          DriverFaultTimer_PhC--;
//////        }
//////      }
//////      /*	
//////      if(Error_flag_t.Driver_fault)
//////      {
//////      if(getRefMotorRPM() > getActMotorRPM())
//////      {
//////      Speed_Diff = getRefMotorRPM() - getActMotorRPM();
//////      if(Speed_Diff < 500)
//////      {
//////      DriverFaultRecoverCounter++;
//////      if(DriverFaultRecoverCounter > 40)
//////      {
//////      DriverFaultRecoverCounter = 0;
//////      Error_flag_t.Driver_fault = false;
//////    }
//////    }
//////    } 
//////    }
//////			else
//////      {
//////      if(final_currCount < SHUTDOWNCURR_THRESHOLD )
//////      {
//////      DriverFaultTimer++;
//////      if(DriverFaultTimer > 40)
//////      {
//////      DriverFaultTimer = 0;
//////      
//////      Error_flag_t.Driver_fault = true;
//////      setMotorState(STANDBY_STATE);
//////    }
//////    }
//////    }
//////      */
//////    }
//////  }
}
/*Used to Under Speed status */
void vCheck_UnderSpeed(void)
{
	static uint16 undespeed_timer;
	if((!Error_flag_t.Stall_error) && (!Error_flag_t.DryRun_error) && (!Error_flag_t.OverCurr_error)&&(!Error_flag_t.UnderTemp_error)  && (!Error_flag_t.Supply_error) && (!Error_flag_t.OverTemp_error) )
  {
		 if(getMotorState() != STANDBY_STATE)
		 {
				if((getActMotorRPM() < UNDERSPEED_THERSHOLD_RPM) && (diffinRPM_minMAX < 150))
				{
					undespeed_timer++;
					if(undespeed_timer > UNDERSPEED_DETECT_TIMER)
					{ 
						undespeed_timer = 0;
						Error_flag_t.UnderSpeed_error = true;
					} 
				}
				else if((getActMotorRPM() > UNDERSPEED_THERSHOLD_RPM) &&  (diffinRPM_minMAX < 150))
				{
					undespeed_timer++;
					if(undespeed_timer > UNDERSPEED_DETECT_TIMER)
					{ 
						undespeed_timer = 0;
						Error_flag_t.UnderSpeed_error = false;
					}
				}
				else
				{
						if(undespeed_timer == RESET){
									undespeed_timer = SET;
								}							
						undespeed_timer--;
				}
		 }	
	}
  /*
  uint16 rmp_diff = 0;
  uint8 ten_percent = 0;
  static int8_t err_underspd_mon_flg;
  
  if(getRefMotorRPM() > getActMotorRPM())
  {
    rmp_diff = getRefMotorRPM() - getActMotorRPM();
  }
  
  if(rmp_diff > 500)
  {
    err_underspd_mon_flg++;
    if(err_underspd_mon_flg >= 40) //2 Sec
    {
      err_underspd_mon_flg =40;
      Error_flag_t.UnderSpeed_error = true;
    }
  }
  else
  {
    err_underspd_mon_flg--;
    if(err_underspd_mon_flg <= 0 )
    {
      err_underspd_mon_flg =0;
      Error_flag_t.UnderSpeed_error = false;
    }
  }
  */
}

/*Used to check battery status */
void vMain_iCheckBattery(void)
{
    static uint8 Battery_underVolt_MntrFlg, Battery_overVolt_MntrFlg;
    
    uiMain_iSupplyADC= (ADC2_VS_Result_mV()/100); /*Getting Supply ADC Counts */
  
    LIN_frame.Lin_supply_Volt = (uint8_t)uiMain_iSupplyADC + 10;
 
  if((!Error_flag_t.Stall_error) && (!Error_flag_t.DryRun_error) && (!Error_flag_t.OverCurr_error) &&(!Error_flag_t.UnderTemp_error) &&  (!Error_flag_t.Driver_fault) && (!Error_flag_t.OverTemp_error))
  {    
    if(uiMain_iSupplyADC >= OVERVOLTAGECUTTOFF_ADC)
    {
      Battery_overVolt_MntrFlg++;
      if(Battery_overVolt_MntrFlg >= BATTERYFLT_DETECT_TIMER)  /* 200 ms*/
      {
        Battery_overVolt_MntrFlg = RESET;
        Error_flag_t.OverVolt_error = true; /*Set Over Voltage Flag */
				setMotorState(STANDBY_STATE);
				blockDiagnosStart = 0;
      }
    }
		if(Error_flag_t.OverVolt_error)
		{
			if(uiMain_iSupplyADC <= OVERVOLTAGERECOVERY_ADC)
			{
				Battery_overVolt_MntrFlg++;
				if(Battery_overVolt_MntrFlg >= BATTERYFLT_DETECT_TIMER)    /* 200 ms*/
				{
					setMotorState(RUN_STATE);
					Battery_overVolt_MntrFlg = RESET;
					Error_flag_t.OverVolt_error = false; /*Reset Over Voltage Flag */
				}
			}	
		}
    

    
    if(uiMain_iSupplyADC <= UNDERVOLTAGECUTTOFF_ADC)
    {
      Battery_underVolt_MntrFlg++;
      if(Battery_underVolt_MntrFlg >= BATTERYFLT_DETECT_TIMER)    /* 200 ms*/
      {
        Battery_underVolt_MntrFlg = RESET; 
        Error_flag_t.UnderVolt_error = true;/*Set Under Voltage Flag */
				setMotorState(STANDBY_STATE);
				blockDiagnosStart = 0;
      }
    }
    
		if( Error_flag_t.UnderVolt_error)
		{
				if(uiMain_iSupplyADC >= UNDERVOLTAGERECOVERY_ADC)
				{
					Battery_underVolt_MntrFlg++;
					if(Battery_underVolt_MntrFlg >= BATTERYFLT_DETECT_TIMER)    /* 200 ms*/
					{
						setMotorState(RUN_STATE);
						Battery_underVolt_MntrFlg = RESET;
						Error_flag_t.UnderVolt_error = false; /*Reset Under Volatge Flag */
					}
				}		
		}
    
    if((Error_flag_t.UnderVolt_error == true) || (Error_flag_t.OverVolt_error == true))
    {
      Error_flag_t.Supply_error = true;
    }
    else
    {
      Error_flag_t.Supply_error = false;
    }
  }
}

/*Used to check Current status */
static uint8_t overCurrTimes = 0;
void vMain_iCheckCurrent(void)
{
static uint16_t overCurrTimer = 0;
static uint16_t overCurrRecoverCounter = 0;
static uint16_t overCurr10SecONTimer;
static uint16_t overCurr10SecOFFTimer;
  if((!Error_flag_t.Stall_error) && (!Error_flag_t.DryRun_error) && (!Error_flag_t.Supply_error)  && (!Error_flag_t.Driver_fault) && (!Error_flag_t.OverTemp_error) &&(!Error_flag_t.UnderTemp_error))
  {
    if(Error_flag_t.OverCurr_error)
    {
      /*run motor for 10 Sec and check if current greater then running current for 2 Sec */
      overCurr10SecOFFTimer++;
      setRefMotorRPM(MAX_RPM);  
      if(overCurr10SecOFFTimer <  OVERCURR_OFFSEC_TIMER)   //wait for 20 Sec
      {
//				if(overCurr10SecOFFTimer == 10)
//				{
//					MagicFunction(ERASEONE_INFLASH);  //erasing overcurr address
//				}
				
				setMotorState(STANDBY_STATE);
			}
			else
      {
				
				overCurr10SecONTimer++;
				setMotorState(RUN_STATE);
				if(overCurr10SecONTimer > OVERCURR_ONSEC_TIMER) //wait for 2 Sec
				{
					setMotorState(STANDBY_STATE);
					overCurr10SecONTimer = 0;
					overCurr10SecOFFTimer = 0;
					overCurrRecoverCounter = 0;
					overCurrTimes++;
				}
		
				if(temp_power < OVERCURR_POWERRECOVER_SET)
				{
					overCurrRecoverCounter++;     
					if(overCurrRecoverCounter > OVERCURR_RECOVER_TIMER) //wait for 3 Sec
					{
						overCurrTimes = 0;
						overCurr10SecONTimer = 0;
						overCurr10SecOFFTimer = 0;
						overCurrRecoverCounter = 0;
						Error_flag_t.OverCurr_error = false;
					}
				}
			}
			
//			if(overCurrTimes == 2){
//				MagicFunction(ERASEONE_INFLASH);  //erasing overcurr address
//			}
			
      if(overCurrTimes >= OVERCURR_RETRY_TIMES)
      {
				overCurr10SecONTimer = 0;
				overCurr10SecOFFTimer = 0;
				setMotorState(STANDBY_STATE);
      } 
      
    }
    else
    {
      if(temp_power > OVERCURR_POWERCUTTOFF_SET)
      {
        if(Emo_Status.MotorState == EMO_MOTOR_STATE_RUN)
        {
          overCurrTimer++;
          if(overCurrTimer > OVERCURRFLT_DETECT_TIMER) /* wait 2 Sec */
          {
            overCurrTimer = RESET;
            Error_flag_t.OverCurr_error = true;
						Main_lStopMotor();
            setMotorState(STANDBY_STATE);
						//MagicFunction(WRITEONE_INFLASH_N_RESET);
          }
        }
      }
      else
      {
        if(overCurrTimer == 0U)
        {
          overCurrTimer = 1U;
        }
        overCurrTimer--;
      }
    }
  }
}


void MagicFunction(int temp)
{		
	uint8 overcurrmodearray[2] = {1,0};
	int NVM_Error;
	uint8* overcurrent_mmAds;
	uint8 is_oneOvrCurr_flagSet;
	
	if(temp == WRITEONE_INFLASH_N_RESET)   //first time when over current detected : so write in flash & reset board
	{	
		NVM_Error = USER_ERASEPG((uint32*)OVERCURRENT_RESET_STATUS_ADDR, 0);
		NVM_Error =  ProgramPage(OVERCURRENT_RESET_STATUS_ADDR, overcurrmodearray, 0, 0, 0); //write 1 
		__NVIC_SystemReset();	
	}
	else if(temp == ERASEONE_INFLASH)  // when 2nd retry done then erash that address because board is in actual overcurrent
	{
		overcurrmodearray[0] = 255;
		NVM_Error = USER_ERASEPG((uint32*)OVERCURRENT_RESET_STATUS_ADDR, 0);
		NVM_Error =  ProgramPage(OVERCURRENT_RESET_STATUS_ADDR, overcurrmodearray, 0, 0, 0); //write 255
	}
	else if(temp == CHECKOVERCURR_RESET_FLAG_INFLASH)  //when board come from hard reset or actual reset, check that address to set overcurr error
	{
		overcurrent_mmAds = (uint8 *)(OVERCURRENT_RESET_STATUS_ADDR); 
		is_oneOvrCurr_flagSet = *overcurrent_mmAds;	
		if(is_oneOvrCurr_flagSet == 1)
		{
			overCurrTimes = 1;
			Error_flag_t.OverCurr_error = true;
		}
		
	}
	
}


/*Reverse direction checking */
void vMain_iCheckReverse(void)
{
  
}


