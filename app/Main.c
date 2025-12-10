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


void findMax(sint16 arr[], uint8 size);


/*******************************************************************************
**                      Private Variable Definitions                          **
*******************************************************************************/

/*Test variable*/
uint16 rms_A_2 = 0u,final_currCount_2;
sint16 speed  = 3500,testing;

bool phase_open = 0;
uint16 monitorbatterycounter = 0;

error_t Error_flag_t;


/*DEFINATION*/
void (*fptr_PumpMode[3])(void) = \
{
	&vMain_PumpActiveMode,
	&vMain_Shutdown,
	&vMain_BootloaderMode
};



/*******************************************************************************
**                      Private Constant Definitions                          **
*******************************************************************************/

/*******************************************************************************
**                      Global Function Definitions                           **
*******************************************************************************/
/** \brief Executes main code.
*
* \param None
* \return None.
*
*/

extern volatile uint16_t Status500uSec_Timer;
TBDRV_Off_Diag state2;

	
#if BOOTLOADER_AVAILABLE	
uint8_t  is_Bootloader_Mode;
	static int NVM_Error;
	uint8 bootmodearray[5] = {0,0,0,0,1};
#endif

extern sint16 PhaseA_Curr_buf[100];
extern bool read_flag;
extern uint16 head;

extern uint8 duty_percent;
/* Allocate one flash page in RAM */


int main(void)
{
#if BOOTLOADER_AVAILABLE
	uint8_t *tempAdd;
#endif
	
  /* Initialize device drivers */
  /* Note: Watchdog is already initialized during startup! */
  TLE_Init();
  Emo_Init();
  LIN_LLD_Init();
  GPT12E_T5_Start();
  GPIO_init();
  
  BDRV_Clr_Sts(LS1_DS | LS2_DS | LS3_DS | HS1_DS | HS2_DS | HS3_DS );
  ManualIntrptEnable();
  
		
  MON_En();
	
	
#if BOOTLOADER_AVAILABLE	
	tempAdd = ((uint8_t *)(READ_MODE_ADD + 4));
	is_Bootloader_Mode = *tempAdd;
	
	if(is_Bootloader_Mode)
	{
		bootmodearray[4] = 0;
		NVM_Error = USER_ERASEPG((uint32*)READ_MODE_ADD, 0);
		NVM_Error =  ProgramPage(READ_MODE_ADD, bootmodearray, 0, 0, 0);
	}
#endif	

	GudStartup();
	
	//MagicFunction(CHECKOVERCURR_RESET_FLAG_INFLASH);
	
	
//  while(1){
//    LIN_LLD_Service();
//    Main_lStartMotor();  
//    (void)WDT1_Service();
//    Emo_setspeedreferenz(speed);
//  }
		
	
#if PVCMT_PWM_MODE_ONLY	
  setPumpState(PUMP_ACTIVE_MODE);
  setMotorState(RUN_STATE);
#endif

#if DRIVER_DETECTION	
  state2 = BDRV_Off_Diagnosis();
  if ((BDRV_Diag_OpenLoad() == true) || (state2.GlobFailSts == true))
  {
    phase_open = true;
    setPumpState(PUMP_ACTIVE_MODE);
    setMotorState(STANDBY_STATE);
    Error_flag_t.Driver_fault = true; 
  } 
#endif
	
	
//#if PVCMT_LIN_MODE
//	if(!Error_flag_t.Driver_fault)
//	{
//		setMotorState(STANDBY_STATE);
//		setPumpState(PUMP_ACTIVE_MODE);
//		setMotorState(RUN_STATE);
//		Main_lStartMotor();
//		duty_percent = 0;
//	}
//#endif
	

	
	while (1)
  {  

			if(ADC2_VS_Result_mV() <= 5000) //5.5V  //5.0 = 204V //5.5 = 228  //6V = 256
			{
				monitorbatterycounter++;
				if(monitorbatterycounter > 40000)
				{
					__NVIC_SystemReset();			
				}
			}
			else
			{
				monitorbatterycounter = 0;
			}
		
#if PVCMT_LIN_MODE  		
    /* LIN Module Service*/
    LIN_LLD_Service();	
#endif
    /* StateMachine Service*/
    (*fptr_PumpMode[getPumpState()])();
    
    /* Watchdog Service */
    (void)WDT1_Service();	
  }
  
  /* 
  while(1){
    LIN_LLD_Service();
    Main_lStartMotor();  
    (void)WDT1_Service();
    Emo_setspeedreferenz(speed);
    rms_A_2 = calculate_rms(PhaseA_Curr_buf, 100);
    final_currCount_2 = rms_A_2 + 1656;
  }

  */
  
  
  
  
  
}
/*******************************************************************************
**                      Private Function Definitions                          **
*******************************************************************************/
uint16 DryrunPhaseCount = 0;
void findMax(sint16 arr[], uint8 size) {
	uint8 i;
    if (size <= 0) {
        // Handle the case where the array is empty or has a negative size.
      //  return -1; // You can choose an appropriate error value.
    }

     DryrunPhaseCount = arr[0]; // Assume the first element is the maximum.

    for (i = 1; i < size; i++) {
        if (arr[i] > DryrunPhaseCount) {
            // If the current element is greater than the current maximum,
            // update the maximum value.
            DryrunPhaseCount = arr[i];
        }
    }
}

void GudStartup(void)
{ 	
uint8 bootmodearray[2] = {1,0};
uint8 is_oneTimepassforGudstart;
uint8* memoryAddress;
int NVM_Error;

//	memoryAddress = (uint8 *)(BLOCKING_RESET_STATUS_ADDR); 
//	is_oneTimepassforGudstart = *memoryAddress;
//	
//	if(is_oneTimepassforGudstart == 255){
//	NVM_Error = USER_ERASEPG((uint32*)BLOCKING_RESET_STATUS_ADDR, 0);
//	NVM_Error =  ProgramPage(BLOCKING_RESET_STATUS_ADDR, bootmodearray, 0, 0, 0); //write 1 
//	__NVIC_SystemReset();
//	}  
//	
//	memoryAddress = (uint8 *)(BLOCKING_RESET_STATUS_ADDR); 
//	is_oneTimepassforGudstart = *memoryAddress;
//	
//	if(is_oneTimepassforGudstart == 1){
//		bootmodearray[0] = 255;
//		NVM_Error = USER_ERASEPG((uint32*)BLOCKING_RESET_STATUS_ADDR, 0);
//		NVM_Error =  ProgramPage(BLOCKING_RESET_STATUS_ADDR, bootmodearray, 0, 0, 0); //write 255
//	} 


	memoryAddress = (uint8 *)(BLOCKING_RESET_STATUS_ADDR); 
	is_oneTimepassforGudstart = *memoryAddress;	

if(is_oneTimepassforGudstart == 255){
	while(1)
	{
		if(ADC2_GetChResult(1U) > 256)  //6.0V
		{
			NVM_Error = USER_ERASEPG((uint32*)BLOCKING_RESET_STATUS_ADDR, 0);
			NVM_Error =  ProgramPage(BLOCKING_RESET_STATUS_ADDR, bootmodearray, 0, 0, 0); //write 1 
			__NVIC_SystemReset();			
		}
		 (void)WDT1_Service();	
	}
}

if(is_oneTimepassforGudstart == 1){
		bootmodearray[0] = 255;
		NVM_Error = USER_ERASEPG((uint32*)BLOCKING_RESET_STATUS_ADDR, 0);
		NVM_Error =  ProgramPage(BLOCKING_RESET_STATUS_ADDR, bootmodearray, 0, 0, 0); //write 255
	}
}
void ManualIntrptEnable(void)
{
  SCUPM->BDRV_IRQ_CTRL.bit.LS1_OC_IE = 1u;
  SCUPM->BDRV_IRQ_CTRL.bit.LS2_OC_IE = 1u;
  SCUPM->BDRV_IRQ_CTRL.bit.LS3_OC_IE = 1u;
  SCUPM->BDRV_IRQ_CTRL.bit.HS1_OC_IE = 1u;
  SCUPM->BDRV_IRQ_CTRL.bit.HS2_OC_IE = 1u;
  SCUPM->BDRV_IRQ_CTRL.bit.HS3_OC_IE = 1u;
}

void GPIO_init(void)
{
  PORT_P01_Output_Set();
  PORT_P01_Output_High_Set();
	PORT_P01_Output_Low_Set();
  //PORT_P01_PullUp_Set();
  
	
  PORT_P02_Output_Set();
  PORT_P02_Output_High_Set();
  PORT_P02_PullUp_Set();
  
  PORT_P03_Output_Set();
  PORT_P03_Output_High_Set();
  PORT_P03_PullUp_Set();
  
}

