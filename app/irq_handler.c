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
/*******************************************************************************
**                      Private Macro Definitions                             **
*******************************************************************************/





/*******************************************************************************
**                      Private Variable Definitions                          **
*******************************************************************************/

uint16_t hall_IC2,hall_IC1,FS_frequency_count;
bool edge_detected;
uint8_t timer_LINorPWM_set = 0U;


/*******************************************************************************
**                      Private Constant Definitions                          **
*******************************************************************************/

/*******************************************************************************
**                      Global Function Definitions                           **
*******************************************************************************/
volatile bool pwmCap_flag =0;

extern error_t Error_flag_t;
extern volatile bool ucMain_iTime1ms;
extern uint16_t dutyIC_Counter;

/*******************************************************************************
**                      Private Function Definitions                          **
*******************************************************************************/

/* In case the VCP supply fails, the motor stops */
void BDRV_Diag_Supply(void)
{
  Main_lStopMotor();
}

/* In case an overcurrent is detected on one of the MOSFETs, the motor will be switched off 
USE FOR OVER CURRENT*/


uint8_t overcurrShrtCKT = 0U;
uint8_t overcurrDS = 0U;
uint8_t overcurrOC = 0U;


void BDRV_Diag(void)
{
  uint32_t hs1_ds_sts = BDRV->CTRL1.bit.HS1_DS_STS;
  uint32_t hs2_ds_sts = BDRV->CTRL1.bit.HS2_DS_STS;
  uint32_t hs3_ds_sts = BDRV->CTRL2.bit.HS3_DS_STS;
  uint32_t ls1_ds_sts = BDRV->CTRL1.bit.LS1_DS_STS;
  uint32_t ls2_ds_sts = BDRV->CTRL1.bit.LS2_DS_STS;
  uint32_t ls3_ds_sts = BDRV->CTRL2.bit.LS3_DS_STS;
  
  uint32_t hs1_oc_sts = BDRV->CTRL1.bit.HS1_OC_STS;
  uint32_t hs2_oc_sts = BDRV->CTRL1.bit.HS2_OC_STS;
  uint32_t hs3_oc_sts = BDRV->CTRL2.bit.HS3_OC_STS;
  uint32_t ls1_oc_sts = BDRV->CTRL1.bit.LS1_OC_STS;
  uint32_t ls2_oc_sts = BDRV->CTRL1.bit.LS2_OC_STS;
  uint32_t ls3_oc_sts = BDRV->CTRL2.bit.LS3_OC_STS;
  
  
  if (hs1_ds_sts || hs2_ds_sts || hs3_ds_sts || ls1_ds_sts || ls2_ds_sts || ls3_ds_sts)
  {
    overcurrDS++;
    /*BDRV_Clr_Sts(BDRV_DS_STS_BITS);
    setMotorState(STANDBY_STATE); */
  }
  
  if (hs1_oc_sts || hs2_oc_sts || hs3_oc_sts || ls1_oc_sts || ls2_oc_sts || ls3_oc_sts)
  {
    overcurrOC++;
    /* BDRV_Clr_Sts(LS1_OC | LS2_OC | LS3_OC | HS1_OC | HS2_OC | HS3_OC);
    Error_flag_t.OverCurr_error = true;
    setMotorState(STANDBY_STATE); */
  }
  
  BDRV_Clr_Sts(BDRV_IRQ_BITS);
	BDRV_Clr_Sts(BDRV_DS_STS_BITS);
	BDRV_Clr_Sts(LS1_OC | LS2_OC | LS3_OC | HS1_OC | HS2_OC | HS3_OC);	
}




void System_TICK_ISR(void)
{
  ucMain_iTime1ms=1U;
}



uint16 input_PWM_Per,capDC;
static uint8 bDC_Per;
bool rd_LIN_signal_flag =1;
bool rd_PWM_signal_flag =0;
uint8 rd_PWM_insideWhile =0;
uint8_t timeroverflow =0;
uint8_t prv_timeroverflow =0;
void PWM_Capture(void)
{
  if(get_rdPWM_signalStatus())
  {
		
    /*PORT_ChangePin(3, PORT_ACTION_TOGGLE); */
    if(pwmCap_flag)
    {
			dutyIC_Counter = RESET;
      /* Timer2 in run mode */
      if (TIMER2->T2CON.bit.TR2 == 1u)
      {
        if (bDC_Per == 0u)
        {
          /* Get the duty cycle */
          capDC = TIMER2_Get_Capture();
          /* Next capture on falling edge */
          TIMER2->T2MOD.bit.EDGESEL = 0u;
          bDC_Per = 1u;			
        }
        else
        {
					rd_PWM_insideWhile++;
          /* Get the PWM period */
          input_PWM_Per = TIMER2_Get_Capture();				
          /* Next capture on rising edge */
          TIMER2->T2MOD.bit.EDGESEL = 1u;
          bDC_Per = 0u;
          /* Reset Timer2 */
          TIMER2_Clear_Count();
					prv_timeroverflow = timeroverflow;
					timeroverflow= 0;
        }
      }
    }
  }
}



void Timer2_overflow_IRQ(void)
{
	timeroverflow++;
}

/*using this timer for Flow Sensor input Capture count*/
void Timer5_cmpt_CB(void){
  static uint8_t test_timer5 =0u;
  test_timer5++;
  if(test_timer5 >30u){
    test_timer5 = RESET;
  }
}



void FlowSenseRisingEdge_CB(void){
	uint16_t tempdiff=0;
	float32 tempFS = 0;
  /*if(edge_detected == 0) */
  {
    hall_IC2 = (uint16_t) GPT12E_T5_Value_Get(); 
    edge_detected = SET;
    
    if(hall_IC2 > hall_IC1)
    {
      FS_frequency_count = hall_IC2 - hall_IC1;
    }
    else
    {
      /* FS_frequency_count =(uint16_t)(65535 - (hall_IC1 - hall_IC2)); */  
      tempdiff = (uint16_t)(hall_IC1 - hall_IC2);
      FS_frequency_count = (tempdiff > 32767u) ? (65535u - tempdiff) : tempdiff;
    }
    hall_IC1 = hall_IC2;
    

   /*  setFSensePeriod_us(FS_frequency_count * 12.8); <<7 timer5 clock freq time */
		
    tempFS = (float32)FS_frequency_count * 12.8f;
    setFSensePeriod_us((uint32_t)tempFS); /* <<7 timer5 clock freq time */
  }
}

void FlowSenseFallingEdge_CB(void){
  static uint8_t timer_test = 0u;
  timer_test++;
  if(timer_test > 1u)
  {
    timer_test=RESET;
  }
  /*	if(edge_detected)
  	{
  		edge_detected = 0;
  		duty_count  = (uint16_t) GPT12E_T5_Value_Get();
  		high_time = duty_count - hall_IC2;
  		duty_percent = high_time*100/period_ms;
  	}	
  */
}



void BDRV_ShrtCKT(void)
{
  overcurrShrtCKT++;
  BDRV_Clr_Sts(BDRV_IRQ_BITS);
 	if(overcurrShrtCKT > 254)
	{
		overcurrShrtCKT = 0;
            //__NVIC_SystemReset();
		Error_flag_t.Driver_fault = true;
		Main_lStopMotor();
		
		BDRV_Clr_Sts(BDRV_ISCLR_DS);
		setPumpState(PUMP_ACTIVE_MODE);
    setMotorState(STANDBY_STATE);
		BDRV_Clr_Sts(BDRV_IRQ_BITS);	
		BDRV_Clr_Sts(BDRV_DS_STS_BITS);
		BDRV_Clr_Sts(BDRV_ISCLR_DS);
		BDRV_Clr_Sts(BDRV_ISCLR_DS);
		//BDRV_Clr_Sts(LS1_OC | LS2_OC | LS3_OC | HS1_OC | HS2_OC | HS3_OC);	

		
	}

}


uint8 getGlitchTimer_LINorPWM(void)
{
  return timer_LINorPWM_set;
}

void setGlitchTimer_LINorPWM(uint8 timercount)
{
  timer_LINorPWM_set = timercount;
}

void set_rdPWM_signalStatus(bool rd_PWMsigal)
{
  rd_PWM_signal_flag = rd_PWMsigal;
}

bool get_rdPWM_signalStatus(void)
{
  return rd_PWM_signal_flag;
}

void set_rdLIN_signalStatus(bool rd_LINsignal)
{
    rd_LIN_signal_flag = rd_LINsignal;
}

bool get_rdLIN_signalStatus(void)
{
  return rd_LIN_signal_flag;
}

void setPwmCap_flag(volatile bool PWM_rd)
{
  pwmCap_flag = PWM_rd;
}

bool getPwmCap_flag(void)
{
  return pwmCap_flag;
}
