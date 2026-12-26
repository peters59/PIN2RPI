/*
 * solenoid.h
 *
 *  Created on: 15.04.2020
 *      Author: jamann
 */

#ifndef SOLENOID_H_
#define SOLENOID_H_

#include <stdbool.h>
#include "common.h"

#define HWRULESWITCHES 3
#define HWRULELENGTH 10						// payload of the LISY command 60

// flags of the LISY command 60
#define HWRULE_TRIGGER 0x01					// switch becomes active: fire the coil
#define HWRULE_RELEASE 0x02					// switch becomes inactive: switch the coil off

typedef enum {
	SOL_IDLE = 0,
	SOL_PULSE,								// on with pulseLevel for pulseTime ms
	SOL_HOLD								// on with holdLevel until switched off
} SOL_PHASE_t;

typedef struct {
	uint8_t phase;
	uint8_t pulseTime;						// remaining ms
	uint8_t recycleTime;					// remaining ms, coil is kept off meanwhile
	uint8_t pulseLevel;						// 0 - 16
	uint8_t holdLevel;						// 0 - 16
	bool byRule;							// has been switched on by a hardware rule
	uint8_t presetPulseTime;
	uint8_t presetRecycleTime;
} sol_t;

typedef struct {
	uint8_t switches[HWRULESWITCHES];		// bit 7 = inverted
	uint8_t flags[HWRULESWITCHES];			// all zero = no rule
	uint8_t pulseTime;
	uint8_t pulsePWM;
	uint8_t holdPWM;
} sol_hw_rule_t;

extern volatile bool enableFliptronics;

void solenoidInit();
void solenoidAllOff();
void solenoidSetPulseTime(uint8_t solenoid, uint8_t pulseTime);
void solenoidSetRecycleTime(uint8_t solenoid, uint8_t recycleTime);
void solenoidPulse (uint8_t Solenoid);
void solenoidPulseEnable (uint8_t Solenoid, uint8_t pulseTime, uint8_t pulsePWM, uint8_t holdPWM);
void solenoidOn (uint8_t Solenoid);
void solenoidOff(uint8_t Solenoid);
uint8_t solenoidGet(uint8_t Solenoid);
void setSolenoidHwRule (const uint8_t* data);
void checkSolenoidHWRules(uint8_t changedSwitch, bool closed);
void checkSolenoids ();
void setSolenoids();
void setFlippers();
void setFliptronics();
void setAux8();


#endif /* SOLENOID_H_ */
