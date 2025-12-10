/**
* @cond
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
**                      Revision Control History                              **
*******************************************************************************/
/* See main.c */

#ifndef MAIN_H
#define MAIN_H

/*******************************************************************************
**                      Includes                                              **
*******************************************************************************/
#include <tle_device.h>
#include <Types.h>
#include "lin_driver_api.h"
#include "genLinConfig.h"

/******************************************************************************
**                      Global Macro Definitions                             **
*******************************************************************************/

/*Macros and Symbolic Constants*/  
#define MucMain_iResetOverCurrent(var)     ((var) &= ~(1u << 0))         /* 0 Times shifting means that changes will be only on bit0 */
#define MucMain_iSetOverCurrent(var)       ((var) |= (1u << 0))

#define MucMain_iResetOverVoltage(var)     ((var) &= ~(1u << 1))         /* 1 Times shifting means that changes will be only on bit1 */
#define MucMain_iSetOverVoltage(var)       ((var) |= (1u << 1))

#define MucMain_iResetUnderVoltage(var)    ((var) &= ~(1u << 2))         /* 2 Times shifting means that changes will be only on bit2 */
#define MucMain_iSetUnderVoltage(var)      ((var) |= (1u << 2))

#define MucMain_iResetWrongDir(var)        ((var) &= ~(1u << 3))        /* 3 Times shifting means that changes will be only on bit4 */
#define MucMain_iSetWrongDir(var)          ((var) |= (1u << 3))

#define MucMain_iReset2(var)               ((var) &= ~(1u << 4))        /* 4 Times shifting means that changes will be only on bit5 */
#define MucMain_iSet2(var)                 ((var) |= (1u << 4))

#define MucMain_iReset3(var)               ((var) &= ~(1u << 5))        /* 5 Times shifting means that changes will be only on bit6 */
#define MucMain_iSet3(var)                 ((var) |= (1u << 5))

#define MucMain_iReset4(var)               ((var) &= ~(1u << 6))        /* 6 Times shifting means that changes will be only on bit7 */
#define MucMain_iSet4(var)                 ((var) |= (1u << 6))

#define PVCMT_7HZ_PWM 													1U
#define PVCMT_LIN_MODE 													1U
#define PVCMT_PWM_MODE_ONLY											0U
#define BLOCKING_RESET_STATUS_ADDR							0x1100F000U
#define OVERCURRENT_RESET_STATUS_ADDR						0x1100F400U


#define DucMain_iBatSensChannel 	        1
#define DucMain_iOverCurr_20sTrial 		10
#define DucMain_iOverCurr_2minTrial 	        10
#define DuiMain_iMaxCurrentAllowed 		930 	/* Over Current ADC(If Phase Nominal Current set to 30A 840 counts means cutoff at 5A current of supply) */
#define DuiMain_iRecoveryCurrent 		650     /* Recovery Current ADC */
#define DuiMain_iOverVoltageADC 		776 	/* Over Voltage Cutoff ADC	        17.5V */
#define DuiMain_iOverVoltRecoveryADC 	        752     /* Over Voltage Recovery ADC		17V */
#define DuiMain_iUnderVoltageADC 		386 	/* Under Voltage Cutoff ADC		9 V */
#define DuiMain_iUnderVoltRecoveryADC           402     /* Under Voltage Recovery ADC	        9.4 V */
#define DuiMain_iAdcOffsetUP  			600     /* No Current ADC or Current ADC offset */
#define DuiMain_iAdcOffsetDW  			100     /* No Current ADC or Current ADC offset */

#define MAX_RPM					7300 /* //6600//5000 */
#define MIN_RPM					1500//1200
#define DERATE_RPM			        2000
#define LIN_CMD_RAW_FACTOR			0.3937
#define MAX_DUTY					100
#define MIN_DUTY					20


#define WAKEUP_INACTIVE    			((0U<< 1) | (0U<<0)) /*0*/
#define WAKEUP_ACTIVE      			((0U<< 1) | (1U<<0)) /*1*/
#define WAKEUP_UNDEFINED   			((1U<< 1) | (0U<<0)) /*2*/
#define WAKEUP_SNA         			((1U<< 1) | (1U<<0)) /*3*/


#define RPM_MONITOR_STATUS_ACTIVE    		((0U<< 1) | (0U<<0)) /*0*/
#define RPM_MONITOR_STATUS_INACTIVE             ((0U<< 1) | (1U<<0)) /*1*/
#define RPM_MONITOR_STATUS_SNA         		((1U<< 1) | (1U<<0)) /*3*/

#define POWER_STATUS_NO_ERROR    		((0U<< 1) | (0U<<0))	
#define POWER_STATUS_ERROR       		((0U<< 1) | (1U<<0))
#define POWER_MONITOR_STATUS_SNA         	((1U<< 1) | (1U<<0))

#define OVER_TEMPERATURE_NO_ERROR    		((0U<< 1) | (0U<<0))
#define OVER_TEMPERATURE_ERROR       		((0U<< 1) | (1U<<0))
#define OVER_TEMPERATURE_SNA         		((1U<< 1) | (1U<<0))

#define OVER_CURRENT_NO_ERROR    		((0U<< 1) | (0U<<0))
#define OVER_CURRENT_ERROR       		((0U<< 1) | (1U<<0))
#define OVER_CURRENT_SNA         		((1U<< 1) | (1U<<0))

#define DRYRUN_NO_ERROR    			((0U<< 1) | (0U<<0))
#define DRYRUN_ERROR       			((0U<< 1) | (1U<<0))
#define DRYRUN_SNA         			((1U<< 1) | (1U<<0))

#define SUPPLY_VOLT_NO_ERROR    		((0U<< 1) | (0U<<0))
#define SUPPLY_VOLT_ERROR       		((0U<< 1) | (1U<<0))
#define SUPPLY_VOLT_SNA         		((1U<< 1) | (1U<<0))

#define BLOCKING_NO_ERROR    			((0U<< 1) | (0U<<0))
#define BLOCKING_ERROR       			((0U<< 1) | (1U<<0))
#define BLOCKING_SNA         			((1U<< 1) | (1U<<0))

#define ELECTRIC_NO_ERROR    			((0U<< 1) | (0U<<0))
#define ELECTRIC_ERROR       			((0U<< 1) | (1U<<0))
#define ELECTRIC_SNA         			((1U<< 1) | (1U<<0))


#define RESPONSE_NO_ERROR    		        ((0U<< 1) | (0U<<0))
#define RESPONSE_ERROR       			((0U<< 1) | (1U<<0))

  
#define DRYRUN_CURRENT_THRESHOLD                2000U         /*  1 A */
#define DRYRUN_PH_CURR_COUNT_THRESHOLD          80U         
#define OVERCURRENT_THRESHOLD                   1400U // for PVCMT 6.0A //2800U//3100U         /* 3100U = 5.5 A(don't know), 2800 = 9A */
#define SHUTDOWNCURR_THRESHOLD                  1680U         /*  0 A */
#define PWMOUT_SCALING_ERROR                    0.036
#define SPEED_INFO_PWM                          4000U         /* 100 */
#define ERROR_INFO_PWM                          8000U         /* 200 - becoz of timer @ 5Hz */
#define ERROR_INFO_4HZPWM                       980U         /* 240 - becoz of timer @ 4Hz */
#define RUN_STATE                               0U
#define STANDBY_STATE                           1U
#define DERATE_STATE                            2U
#define CURRENT_SCALING_FACTOR									470


#define OVERVOLTAGERECOVERY_ADC									150U   /* Over Voltage Recovery ADC		774U = 17V  */
#define OVERVOLTAGECUTTOFF_ADC 									155U
#define UNDERVOLTAGECUTTOFF_ADC 								71U 
#define UNDERVOLTAGERECOVERY_ADC								77U   /* Under Voltage Recovery ADC  424U =  9.5 V  */ 

#define PUMP_ACTIVE_MODE                        0U
#define PUMP_SHUTDOWN_MODE                      1U
#define PUMP_BOOTLOADER_MODE                    2U


#define DRYRUN_ERROR_PWM                        802
#define STALL_ERROR_PWM                         1402
#define OVERTEMP_ERROR_PWM                      1202
#define OVERVOLT_ERROR_PWM                      402
#define UNDERVOLT_ERROR_PWM                     602
#define DRIVERFAULT_ERROR_PWM                   1602
#define OVERCURR_ERROR_PWM                      202
#define UNDERSPEED_ERROR_PWM                    1002


/*INVERTED PWM*/
#define DRYRUN_ERROR_4HzPWM                        225    //25 count = 10 percent 
#define STALL_ERROR_4HzPWM                         75
#define OVERTEMP_ERROR_4HzPWM                      200
#define OVERVOLT_ERROR_4HzPWM                      30     //adjusted for duty match
#define UNDERVOLT_ERROR_4HzPWM                     55			//adjusted for duty match
#define DRIVERFAULT_ERROR_4HzPWM                   100  	// TODO : not using in this version
#define OVERCURR_ERROR_4HzPWM                      150
#define PWM_PERIOD_NOT_INRANGE_ERROR_4HzPWM        100
#define PWM_LESS_DUTY_ERROR_4HzPWM                 175
#define PWM_INVERT_OFFSET_4HzPWM												 250

#define SET                                     1U        
#define RESET                                   0U       

#define DUTY_INPCAP_COUNTER                     2000U

#define FIVE_MS_TIMER                           5U     
#define FIFTY_MS_TIMER                          10U    
#define FOURHUNDERFIFTY_MS_TIMER                30//90U    
#define ONE_SEC_TIMER                           20U    
#define FIVE_SEC_LIN_TIMER                      5000U  
#define FIVE_SEC_PWM_TIMER                      5U  
#define DRYRUN_10SEC_TIMER                      200U
#define DRYRUN_3SEC_TIMER                       60U
#define DRYRUN_5SEC_TIMER                       100U
#define DRYRUN_OFFSEC_TIMER                     400U
#define DRYRUN_ONSEC_TIMER                      60U
#define DRYRUN_RETRY_TIMES                      3U
#define DRYRUN_ESTIMATE_CURR_OFFSET             20U 
#define DRYRUN_DETECT_TIMER                     60U //40U 
#define DRIVERFAULT_OFFSEC_TIMER                400U //400U
#define DRIVERFAULT_ONSEC_TIMER                 60U
#define DRIVERFAULT_RETRY_TIMES                 10U
#define UNDERSPEED_DETECT_TIMER                 400U
#define UNDERSPEED_THERSHOLD_RPM                1100U
#define OVERCURR_OFFSEC_TIMER									  4000U
#define OVERCURR_ONSEC_TIMER									  400U
#define OVERCURR_RECOVER_TIMER									600U
#define OVERCURR_RETRY_TIMES                		20U
#define OVERCURR_POWERCUTTOFF_SET						  	1700U
#define OVERCURR_POWERRECOVER_SET								1200U
#if PVCMT_7HZ_PWM
#define BLOCKING_7_5SEC_TIMER                   400U
#define BLOCKING_1_5SEC_TIMER                   460U
#endif
#define BLOCKING_7SEC_TIMER                     140U
#define BLOCKING_3SEC_TIMER                     60U
#define BLOCKING_RECOVRY_1SEC_TIMER             20U
#define BLOCKING_REF_ACTSPEED_DIFF              500
#define BLOCKING_RETRY_TIMES                    10U
#define BLOCKING_MIN_SPEED                      400U
#define BLOCKING_DETECT_TIMER                   80U 
#define OVERRTEMP_10SEC_TIMER                   200U

#define DRIVERFLT_MIN_PHASECURR                 50
#define DRVIERFLT_DETECT_TIME                   40U

#define BATTERYFLT_DETECT_TIMER                 4U
#define OVERCURRFLT_DETECT_TIMER                400U

#define UPPER_1KHZ_PWM                          2450U
#define LOWER_1KHZ_PWM                          25500U

#define LOWER_7HZ_PWM                           12900U //@ 4Hz(65535+12900)   //52260U --@ 6 Hz   //65340U
#define UPPER_7HZ_PWM                           32620U //@9.6Hz               //39180U --@ 8 Hz  // 32670U


#define MIN_DUTYCYC_7HZ                           20U
#define MAX_DUTYCYC_7HZ                           100U
#define LOWER_ON_DUTYCYC_7HZ                      20U
#define MIN_START_THRESHOLD_DUTY_7HZ              40U




#define LIN_TEMPRATURE_OFFSET                   50
#define UPPER_DERATE_TEMP                       125
#define UPPER_RECOVERY_TEMP                     125
#define UPPER_CUTOFF_TEMP                       135
#define LOWER_CUTOFF_TEMP                       -50   //** -50 is equal to -35, added -50 instead of -35 because of i added -15 OFFSET in equation for upper side temperautres 
#define LOWER_RECOVERY_TEMP                     -45		//** -45 is equal to -30, added -45 instead of -30 because of i added -15 OFFSET in equation for upper side temperautres
#define SHUNT_OFFSET                            1656U
#define DERATE_RPM_TEMP		                      130


#define LOWER_GLITCH_FOR_LIN                    38000U
#define HIGHER_GLITCH_FOR_LIN                   41000U        
#define GLITCH_COUNTER_FOR_LIN                  10U

#define SCANNING_DRYRUN_RPM											2200

#define DRYRUN_DETECTION     										1
#define BLOCKING_DETECTION											1

#define WRITEONE_INFLASH_N_RESET          			1
#define ERASEONE_INFLASH                  			2
#define CHECKOVERCURR_RESET_FLAG_INFLASH      	3

#define DETECTION																1

#if DETECTION
#define DRYRUN_DETECTION     										1
#define VBET_DETECTION													1
#define TEMP_DETECTION													1
#define BLOCK_DETECTION													1
#define CURR_DETECTION													1
#define DRIVER_DETECTION												1
#define UNDERSPEED_DETECTION										0
#define TEMP_DERATING_DETECTION									1
#define POSTRUN_ACTIVE													0
#endif
#define MOTOR_DIRECTION_CCW     								0
#define INVERTING_PWM_SINGAL_INOUT							0

/*******************************************************************************
**                      Global Type Definitions                               **
*******************************************************************************/

/*******************************************************************************
**                      Global Variable Declarations                          **
*******************************************************************************/

/*******************************************************************************
**                      Global Function Declarations                           **
*******************************************************************************/



void ManualIntrptEnable(void);
void GPIO_init(void);
void GudStartup(void);

void vMainRun(void);
void vMainStandby(void);
void vMainDerate(void);
void vMain_BootloaderMode(void);
void vMain_PumpActiveMode(void);
void vMain_Shutdown(void);
uint32 calculate_rms(const sint16 buffer[], uint8 buffer_size);

void setPumpState(uint8_t pumpstate);
uint8_t getPumpState(void);
uint8_t getMotorState(void);
void setMotorState(uint8_t motorstate);
void setFSensePeriod_us(uint32 flowSensePrdUsec);
uint32 getFSensePeriod_us(void);
void setGlitchTimer_LINorPWM(uint8 timercount);
uint8 getGlitchTimer_LINorPWM(void);
void setRefMotorRPM(sint16 motorrpm);
sint16 getRefMotorRPM(void);
sint16 getActMotorRPM(void);
void cal_RPMfromDutyLINPWM(void);
void cal_PWMsignal_Err(void);
void set_LINframeStatus(void);

void set_rdPWM_signalStatus(bool rd_PWMsigal);
bool get_rdPWM_signalStatus(void);
void set_rdLIN_signalStatus(bool rd_LINsignal);
bool get_rdLIN_signalStatus(void);
void setPwmCap_flag(volatile bool PWM_rd);
bool getPwmCap_flag(void);

uint16 getEstimatedRefCurr(void);
void setEstimatedRefCurr(sint16 RefRPM);
uint16 getEstimatedDryRunCurr(void);
void setEstimatedDryRunCurr(sint16 RefRPM);

void setSpeedInfoPercent(sint16 ActRPM);
uint8_t getSpeedInfoPercent(void);

void findMinMaxofSpeed(sint16 arr[], uint8 size);
void pfc_calculate_rms_current(void);
uint32_t calculate_sqrt(uint32_t value, uint32_t initial_guess);
sint16 findMax_ActaulCurrent(sint16 arr[], uint8 size);
void calculate_current(void);

/*******************************************************************************
**                      Private Function Declarations                         **
*******************************************************************************/
void Main_lStartMotor(void);
void Main_lStopMotor(void);



typedef struct
{
  bool DryRun_error;
  bool Stall_error;
  bool UnderSpeed_error;
  bool OverTemp_error;
	bool UnderTemp_error;
  bool UnderVolt_error;
  bool OverVolt_error;
  bool Driver_fault;
  bool OverCurr_error;
  bool Response_error;
  bool Supply_error;
	
#if PVCMT_7HZ_PWM	
	bool No_PWMSingal_error;
	bool PWM_DutyLess_error;
	bool PWMSignal_NotinRange_error;
#endif
	
}error_t;

typedef struct
{
  uint8 Lin_target_Spd_pcnt : 8;
  uint8 Lin_Act_Spd_pcnt : 8;
  uint8 Lin_supply_Volt : 8;
  uint8 Lin_IC_Temp : 8;
  uint8 Lin_Curr : 8;
	uint8 LIN_soft_Ver : 8;
	uint8 LIN_Supplier : 4;
	uint8 LIN_postRUN_req : 3;
  uint8 Lin_wakeup : 2;
  uint8 Lin_RPM_status : 2;
  uint8 Lin_Power_status : 2;
  uint8 Lin_OverTemp_err : 2;
  uint8 Lin_OverCurr_err : 2;
  uint8 Lin_DryRun_err : 2;
  uint8 Lin_supply_err : 2;
  uint8 Lin_blocking_err : 2;
  uint8 Lin_electric_err : 2;
  uint8 Lin_Response_err : 2;	
	uint8 Lin_AirPresent_err : 2;
}LIN_frame_t;




/*******************************************************************************
**                      Global Inline Function Definitions                    **
*******************************************************************************/

#endif
