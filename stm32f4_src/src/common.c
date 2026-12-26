/*
 * common.c
 *
 *  Created on: 15.04.2020
 *      Author: jamann
 */

#include "common.h"
#include "solenoid.h"
#include "lamps.h"
#include "switches.h"
#include "sound.h"

#define DATAPINS_E 0xFD00						// PE8, PE10-PE15 = D7,D2,D4,D3,D1,D5,D0

typedef enum {
	BOARD_OFF = 0,								// BLANKING active, all driver latches are kept at zero
	BOARD_FLUSH,								// latches will be cleared once more, then the outputs get enabled
	BOARD_RUN									// normal operation
} BOARD_STATE_t;

volatile uint32_t msTicks = 0;

static volatile BOARD_STATE_t boardState = BOARD_OFF;
static volatile uint16_t watchdog = 0;
static volatile bool boardInitialised = false;	// no output before the host has sent INIT (100)
static volatile bool watchdogTripped = false;	// reported with the next watchdog command

/*
 * The output drivers are slow (2MHz) and the strobes pass a CMOS 4050 while the
 * data passes a much faster 74LS240. So the data has to be stable for a while
 * before and after the strobe.
 */
void busDelay(){
	for (volatile int i = 0; i < 8; i++)		// > 0.3us at 168MHz
		__NOP();
}

void setData (uint8_t data){
	uint16_t set = ((data&1) << 15) | ((data&2) << 12) | ((data&4) << 8) | ((data&8) << 9) | ((data&16) << 7) | ((data&32) << 9) | ((data&128) << 1);
	portWrite(GPIOE, set, DATAPINS_E & ~set);
	if (data & 64)
		portWrite(GPIOB, GPIO_Pin_10, 0);
	else
		portWrite(GPIOB, 0, GPIO_Pin_10);
}

void clearData (){
	setData(0);
}

uint8_t getData (){
	uint8_t data = pinGet(D0) | (pinGet(D1)<<1) | (pinGet(D2)<<2) | (pinGet(D3)<<3) | (pinGet(D4)<<4) | (pinGet(D5)<<5) | (pinGet(D6)<<6) | (pinGet(D7)<<7);
	return data;
}

void switchDataToInput(){
	GPIOE->MODER &= ~(GPIO_MODER_MODER15);
	GPIOE->MODER &= ~(GPIO_MODER_MODER13);
	GPIOE->MODER &= ~(GPIO_MODER_MODER10);
	GPIOE->MODER &= ~(GPIO_MODER_MODER12);
	GPIOE->MODER &= ~(GPIO_MODER_MODER11);
	GPIOE->MODER &= ~(GPIO_MODER_MODER14);
	GPIOB->MODER &= ~(GPIO_MODER_MODER10);
	GPIOE->MODER &= ~(GPIO_MODER_MODER8);
}

void switchDataToOutput(){
	GPIOE->MODER |= GPIO_MODER_MODER15_0;
	GPIOE->MODER |= GPIO_MODER_MODER13_0;
	GPIOE->MODER |= GPIO_MODER_MODER10_0;
	GPIOE->MODER |= GPIO_MODER_MODER12_0;
	GPIOE->MODER |= GPIO_MODER_MODER11_0;
	GPIOE->MODER |= GPIO_MODER_MODER14_0;
	GPIOB->MODER |= GPIO_MODER_MODER10_0;
	GPIOE->MODER |= GPIO_MODER_MODER8_0;
}

void setAdd(uint8_t address){
	uint16_t set = (address & 0x1F) << 8;
	portWrite(GPIOD, set, 0x1F00 & ~set);
}

void setGroup(PIN_NAME_t pinName, uint8_t cmd){
	pinOff(pinName);
	setData(cmd);
	busDelay();
	pinOn(pinName);
	busDelay();
	clearData();
}

/*
 * Called by the host command INIT. Does not touch the driver bus, this is only
 * done by the timer interrupt. The outputs get enabled there after all latches
 * have been cleared, because their content is random after power up.
 */
uint8_t initBoard(){
	uint32_t primask = enterCritical();
	boardState = BOARD_OFF;
	pinOff(BLANK);
	leaveCritical(primask);
	pinOff(RST);
	busDelay();
	pinOn(RST);
	solenoidInit();
	lampMatrixInit();
	switchMatrixInit();
	primask = enterCritical();
	watchdog = WATCHDOG_MS;
	watchdogTripped = false;
	boardInitialised = true;
	boardState = BOARD_FLUSH;
	leaveCritical(primask);
	return 0;
}

bool boardRunning(){
	return boardState == BOARD_RUN;
}

/*
 * Timer interrupt, every ms. Has to be called before the outputs are written.
 * Trips every time the host is silent, not only once after INIT.
 */
void checkWatchdog (){
	if (watchdog > 0)
		watchdog--;
	if (watchdog == 0 && boardState != BOARD_OFF){
		boardState = BOARD_OFF;
		watchdogTripped = true;
		solenoidAllOff();
		stopSound();
	}
	if (boardState == BOARD_OFF)
		pinOff(BLANK);
}

/*
 * Timer interrupt, every ms, after the outputs have been written.
 */
void updateOutputEnable(){
	if (boardState == BOARD_FLUSH){
		boardState = BOARD_RUN;
		pinOn(BLANK);
	}
}

/*
 * Called for every valid command from the host. If the watchdog had tripped the
 * outputs are enabled again. Coils stay off until they get a new command, lamps,
 * coil settings and hardware rules are still there. The host does not notice a
 * trip by itself and would not send them again.
 */
void setWatchdog(){
	uint32_t primask = enterCritical();
	watchdog = WATCHDOG_MS;
	if (boardInitialised && boardState == BOARD_OFF)
		boardState = BOARD_FLUSH;
	leaveCritical(primask);
}

/*
 * 0 = OK, 1 = watchdog has tripped since the last call
 */
uint8_t getWatchdogStatus(){
	uint32_t primask = enterCritical();
	uint8_t ret = watchdogTripped ? 1 : 0;
	watchdogTripped = false;
	leaveCritical(primask);
	return ret;
}

/*
 * Independent watchdog of the STM32. It is only fed by the timer interrupt. If
 * this one stops for any reason (hard fault, endless loop) no coil would be
 * switched off any more, so the controller gets reset.
 */
void hardwareWatchdogInit(){
	DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_IWDG_STOP;	// do not reset at a breakpoint
	IWDG->KR = 0xCCCC;							// start, also starts the LSI
	IWDG->KR = 0x5555;							// allow access
	IWDG->PR = 3;								// LSI (17-47kHz) / 32
	IWDG->RLR = 50;								// 34 - 94ms
	while (IWDG->SR != 0){						// wait for the update
	}
	IWDG->KR = 0xAAAA;
}

void hardwareWatchdogFeed(){
	IWDG->KR = 0xAAAA;
}
