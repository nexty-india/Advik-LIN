/**

* @cond

***********************************************************************************************************************

*

* Copyright (c) 2018, Infineon Technologies AG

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

#ifndef FOC_DEFINES_H

#define FOC_DEFINES_H
 
#define INDUCTION 					0.000085 //set induction value (Hanry) -->divide by 2 of actual value
#define RESISTANCE 					0.055			//set resistance value (Ohm) -->divide by 2 of actual value
#define MAX_POWER						22			// Always check with motor (MIN = 15, MAX = 36),eg 30 for 140W
#define MAXIMUM_SPEED				8000			// if target is 7000 then value is approx. 8000,7500

#define NO_OF_POLEPAIR			2					// MOTOR pole pair
 
/* XML Version 2.0.6 */

#define FOC_XML_VERSION (20006)
 
#define FOC_CUR_ADJUST (0.50)
 
#define FOC_END_START_SPEED 800//(0x12C) /*decimal 300*/
 
#define FOC_En (0x1) /*decimal 1*/
 
#define FOC_FLUX_ADJUST (0.22)
 
#define FOC_L_PHASE 	INDUCTION//0.000144
 
#define FOC_MAX_CUR_SPEED 1000
 
#define FOC_MAX_NEG_REF_CUR 0
 
#define FOC_MAX_POS_REF_CUR MAX_POWER
 
#define FOC_MAX_SPEED MAXIMUM_SPEED /*decimal 7000*/
 
#define FOC_MIN_CUR_SPEED 1000
 
#define FOC_MIN_NEG_REF_CUR 0 /*decimal 4294967293*/
 
#define FOC_MIN_POS_REF_CUR 9//(0x3) /*decimal 3*/
 
#define FOC_NOM_CUR 21//(0x9) /*decimal 7*/
 
#define FOC_POLE_PAIRS NO_OF_POLEPAIR//(0x2) /*decimal 2*/
 
#define FOC_PWM_FREQ 15000//(0x4E20) /*decimal 20000*/
 
#define FOC_PWM_PERIOD 67
 
#define FOC_R_PHASE 		RESISTANCE
 
#define FOC_R_SHUNT (0.005)
 
#define FOC_SPEED_FILT_TIME (0.03)
 
#define FOC_SPEED_KI 150//(0x384) /*decimal 900*/
 
#define FOC_SPEED_KP 250//(0x5DC) /*decimal 1500*/
 
#define FOC_START_ACCEL 1500//(0x7D0) /*decimal 2000*/
 
#define FOC_START_CUR (0x3) /*decimal 2*/
 
#define FOC_START_CUR_IF (0x2) /*decimal 2*/
 
#define FOC_START_FREQ_ZERO (0x1) /*decimal 1*/
 
#define FOC_SWITCH_ON_SPEED (0x64) /*decimal 100*/
 
#define FOC_ZERO_VEC_TIME (0.01)
 
#endif /* FOC_DEFINES_H */

 