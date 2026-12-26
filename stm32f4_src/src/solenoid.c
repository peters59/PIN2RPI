/*
 * solenoid.c
 *
 *  Created on: 15.04.2020
 *      Author: jamann
 */

#include "main.h"
#include "solenoid.h"
#include "switches.h"
#include <string.h>

#define DEFAULTPULSETIME 20
#define DEFAULTRECYCLETIME (DEFAULTPULSETIME * 2)

static const uint16_t pwmPattern[17]={
	0b0000000000000000,		//0
	0b0000000000000001,		//1
	0b0000000100000001,		//2
	0b0000100000100001,		//3
	0b0001000100010001,		//4
	0b0010010001001001,		//5
	0b0100100101001001,		//6
	0b0101010001010101,		//7
	0b0101010101010101,		//8
	0b0011100011100111,		//9
	0b0101110101011101,		//10
	0b0101110111011101,		//11
	0b0111011101110111,		//12
	0b0111101111101111,		//13
	0b0111111101111111,		//14
	0b1111111101111111,		//15
	0b1111111111111111,		//16
};

#define SOLGROUPS (NUMBEROFSOLENOIDS / 8)

static sol_t sol[NUMBEROFSOLENOIDS];
static sol_hw_rule_t solHWRule[NUMBEROFSOLENOIDS];	// one rule per solenoid as defined by LISY
static uint8_t solStatus[SOLGROUPS];				// 1-32, WPC95 flipper, fliptronics, aux 8 driver board
static uint8_t pwmBitpos = 0;

// These boards are only accessed cyclically if one of their coils is used. The
// flags are never cleared, so the latches will always be updated afterwards.
static volatile bool enableWPC95Flipper = false;
volatile bool enableFliptronics = false;
static volatile bool enableAux8 = false;


/*
 * Converts the number used by LISY (1 - 56) and enables the board of the coil.
 * NULL if there is no such coil.
 */
static sol_t* getSolenoid(uint8_t solenoid){
	if (solenoid < 1 || solenoid > NUMBEROFSOLENOIDS)
		return NULL;
	solenoid--;
	if (solenoid >= 48)
		enableAux8 = true;
	else if (solenoid >= 40)
		enableFliptronics = true;
	else if (solenoid >= 32)
		enableWPC95Flipper = true;
	return &sol[solenoid];
}

static uint8_t pwmLevel(uint8_t pwm){
	if (pwm == 0)
		return 0;
	uint8_t level = (pwm + 1) / 16;
	return level ? level : 1;
}

void solenoidSetPulseTime(uint8_t solenoid, uint8_t pulseTime){
	sol_t* s = getSolenoid(solenoid);
	if (s)
		s->presetPulseTime = pulseTime;
}

void solenoidSetRecycleTime(uint8_t solenoid, uint8_t recycleTime){
	sol_t* s = getSolenoid(solenoid);
	if (s)
		s->presetRecycleTime = recycleTime;
}

void solenoidInit(){
	uint32_t primask = enterCritical();
	memset(sol,0x00,sizeof(sol));
	memset(solHWRule,0x00,sizeof(solHWRule));
	for (int i=0; i < NUMBEROFSOLENOIDS; i++) {
		sol[i].presetPulseTime = DEFAULTPULSETIME;
		sol[i].presetRecycleTime = DEFAULTRECYCLETIME;
	}
	leaveCritical(primask);
}

// has to be called with interrupts disabled or by the timer interrupt
static void switchOff(sol_t* s){
	if (s->phase != SOL_IDLE){
		s->phase = SOL_IDLE;
		if (s->recycleTime == 0)				// otherwise it was still waiting
			s->recycleTime = s->presetRecycleTime;
	}
	s->byRule = false;
}

// has to be called with interrupts disabled or by the timer interrupt
static bool switchOn(sol_t* s, uint8_t pulseTime, uint8_t pulseLevel, uint8_t holdLevel){
	if (s->phase != SOL_IDLE)
		return false;
	if (pulseLevel == 0)
		pulseTime = 0;
	s->pulseTime = pulseTime;
	s->pulseLevel = pulseLevel;
	s->holdLevel = holdLevel;
	s->byRule = false;
	if (pulseTime)
		s->phase = SOL_PULSE;
	else if (holdLevel)
		s->phase = SOL_HOLD;
	return s->phase != SOL_IDLE;
}

/*
 * Switches all coils off, but keeps the settings and the hardware rules
 */
void solenoidAllOff(){
	uint32_t primask = enterCritical();
	for (int i=0; i < NUMBEROFSOLENOIDS; i++)
		switchOff(&sol[i]);
	leaveCritical(primask);
}

void solenoidPulse (uint8_t Solenoid){
	sol_t* s = getSolenoid(Solenoid);
	if (!s)
		return;
	uint32_t primask = enterCritical();
	switchOn(s, s->presetPulseTime, 16, 0);
	leaveCritical(primask);
}

void solenoidPulseEnable (uint8_t Solenoid, uint8_t pulseTime, uint8_t pulsePWM, uint8_t holdPWM){
	sol_t* s = getSolenoid(Solenoid);
	if (!s)
		return;
	uint32_t primask = enterCritical();
	switchOn(s, pulseTime, pwmLevel(pulsePWM), pwmLevel(holdPWM));
	leaveCritical(primask);
}

void solenoidOn (uint8_t Solenoid){
	sol_t* s = getSolenoid(Solenoid);
	if (!s)
		return;
	uint32_t primask = enterCritical();
	s->holdLevel = 16;
	s->phase = SOL_HOLD;
	s->byRule = false;						// the host has taken over
	leaveCritical(primask);
}

void solenoidOff(uint8_t Solenoid) {
	sol_t* s = getSolenoid(Solenoid);
	if (!s)
		return;
	uint32_t primask = enterCritical();
	switchOff(s);
	leaveCritical(primask);
}

uint8_t solenoidGet(uint8_t Solenoid) {
	if (Solenoid < 1 || Solenoid > NUMBEROFSOLENOIDS)
		return 0x02;
	sol_t* s = &sol[Solenoid-1];
	return (s->phase != SOL_IDLE && s->recycleTime == 0) ? 0x01 : 0x00;
}

/*
 * Payload of the LISY command 60:
 * solenoid, switch 1-3, pulse time, pulse PWM, hold PWM, flags of switch 1-3
 */
void setSolenoidHwRule (const uint8_t* data){
	sol_t* s = getSolenoid(data[0]);
	if (!s)
		return;
	sol_hw_rule_t* rule = &solHWRule[data[0]-1];
	uint32_t primask = enterCritical();
	if (s->byRule)							// nobody would switch it off any more
		switchOff(s);
	for (int i = 0; i < HWRULESWITCHES; i++){
		rule->switches[i] = data[1+i];
		rule->flags[i] = data[7+i];
	}
	rule->pulseTime = data[4];
	rule->pulsePWM = data[5];
	rule->holdPWM = data[6];
	leaveCritical(primask);
}

/*
 * Timer interrupt, for every switch that has changed
 */
void checkSolenoidHWRules(uint8_t changedSwitch, bool closed){
	if (!boardRunning())
		return;
	for (int c = 0; c < NUMBEROFSOLENOIDS; c++){
		sol_hw_rule_t* rule = &solHWRule[c];
		for (int i = 0; i < HWRULESWITCHES; i++){
			uint8_t flags = rule->flags[i];
			if (!flags || (rule->switches[i] & 0x7F) != changedSwitch)
				continue;
			bool active = (rule->switches[i] & 0x80) ? !closed : closed;
			if (active && (flags & HWRULE_TRIGGER)){
				// Slings and pops ignore hits during the recycle time. A flipper
				// has to come up later if the button is still pressed then.
				if (sol[c].recycleTime == 0 || (flags & HWRULE_RELEASE)){
					if (switchOn(&sol[c], rule->pulseTime, pwmLevel(rule->pulsePWM), pwmLevel(rule->holdPWM)))
						sol[c].byRule = true;
				}
			}
			if (!active && (flags & HWRULE_RELEASE) && sol[c].byRule)
				switchOff(&sol[c]);
		}
	}
}

static uint8_t calcSolGroup(uint8_t offset){
	uint8_t var = 0;
	for (int i = 0; i < 8; i++){
		sol_t* s = &sol[i+offset];
		uint8_t level = 0;
		if (s->recycleTime > 0) {
			s->recycleTime--;
			continue;
		}
		if (s->phase == SOL_PULSE) {
			level = s->pulseLevel;
			s->pulseTime--;
			if (s->pulseTime == 0){
				if (s->holdLevel)
					s->phase = SOL_HOLD;
				else
					switchOff(s);
			}
		}
		else if (s->phase == SOL_HOLD)
			level = s->holdLevel;
		var |= ((pwmPattern[level]>>pwmBitpos)&0x01)<<i;
	}
	return var;
}

/*
 * Timer interrupt, every ms. Calculates the state of all coils.
 */
void checkSolenoids (){
	pwmBitpos++;
	if (pwmBitpos == 16)
		pwmBitpos = 0;
	if (boardRunning()){
		for (int i = 0; i < SOLGROUPS; i++)
			solStatus[i] = calcSolGroup(i*8);
	}
	else {
		memset(solStatus,0x00,sizeof(solStatus));
		for (int i = 0; i < NUMBEROFSOLENOIDS; i++){	// the coils are cooling down meanwhile
			if (sol[i].recycleTime > 0)
				sol[i].recycleTime--;
		}
	}
}

/*
 * The following functions write the state to the latches. As long as the board
 * is not running all of them are cleared, no matter which boards are used.
 */
void setSolenoids()	{
	pinOff(PWREN);
	setGroup(SOL2,solStatus[0]);
	setGroup(SOL4,solStatus[1]);
	setGroup(SOL3,solStatus[2]);
	setGroup(SOL1,solStatus[3]);
	pinOn(PWREN);
}

void setFlippers()	{
	if (enableWPC95Flipper || !boardRunning()){
		pinOff(PWREN);
		setGroup(SW_JMP_1,solStatus[4]);
		pinOn(PWREN);
	}
}

void setFliptronics()	{
	if (enableFliptronics || !boardRunning()){
		pinOff(SNDEN);
		setAdd(0x14); // fliptronics board
		setData(solStatus[5]^0xFF);
		busDelay();
		pinOn(WDEN);
		busDelay();
		pinOff(WDEN);
		busDelay();
		pinOn(SNDEN);
		setAdd(0x00);
		clearData();
	}
}

void setAux8()	{
	if (enableAux8 || !boardRunning()){
		pinOff(DISEN);
		setGroup(DIS_STROBE,solStatus[6]);
		pinOff(DIS_STROBE);
		pinOn(DISEN);
	}
}
