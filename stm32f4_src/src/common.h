/*
 * common.h
 *
 *  Created on: 15.04.2020
 *      Author: jamann
 */

#ifndef COMMON_H_
#define COMMON_H_

#include <stdbool.h>
#include "stm32f4xx_gpio.h"
#include "stm32_pin.h"

#define WATCHDOG_MS 1000						// outputs go off if the host is silent for this long

extern volatile uint32_t msTicks;				// 1ms counter, incremented by the timer interrupt

/*
 * The timer interrupt has the highest priority and preempts the USB and I2C
 * interrupts in which the commands are executed. Everything that both sides
 * change has to be protected.
 */
static inline uint32_t enterCritical(void){
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	__asm__ volatile ("" ::: "memory");		// this CMSIS version has no barrier in there
	return primask;
}

static inline void leaveCritical(uint32_t primask){
	__asm__ volatile ("" ::: "memory");
	__set_PRIMASK(primask);
}

void busDelay();
void setData (uint8_t data);
void clearData ();
void switchDataToInput();
void switchDataToOutput();
uint8_t getData ();
void setAdd(uint8_t address);
void setGroup(PIN_NAME_t pinName, uint8_t cmd);

uint8_t initBoard();
bool boardRunning();
void checkWatchdog ();
void updateOutputEnable();
void setWatchdog();
uint8_t getWatchdogStatus();
void hardwareWatchdogInit();
void hardwareWatchdogFeed();

#endif /* COMMON_H_ */
