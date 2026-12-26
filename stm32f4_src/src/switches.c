/*
 * switches.c
 *
 *  Created on: 15.04.2020
 *      Author: jamann
 */

#include "main.h"
#include "common.h"
#include "switches.h"
#include "solenoid.h"
#include <string.h>


#define SWITCHMATRIXBYTES (NUMBEROFSWITCHES / 8)
#define CHANGEDSWITCHBUFFERSIZE 128
#define NOCHANGE 127

static uint8_t switchSample1[SWITCHMATRIXBYTES] = {};			// last raw state
static uint8_t switchSample2[SWITCHMATRIXBYTES] = {};			// raw state before
static volatile uint8_t switchMatrix[SWITCHMATRIXBYTES] = {};	// debounced state
static uint8_t reportedSwitches[SWITCHMATRIXBYTES] = {};		// state that is known to the host
static uint8_t changedSwitchBuf[CHANGEDSWITCHBUFFERSIZE] = {};
static int chgSwBufIdx = 0;
static int chgSwIdx = 0;


static void addChangedSwitch(uint8_t event){
	int next = chgSwBufIdx + 1;
	if (next == CHANGEDSWITCHBUFFERSIZE)
		next = 0;
	if (next == chgSwIdx)					// full, getNextChangedSwitch() will find the change nevertheless
		return;
	changedSwitchBuf[chgSwBufIdx] = event;
	chgSwBufIdx = next;
}

/*
 * Timer interrupt. A switch has to have the same state for three samples in a
 * row (2 - 3ms) before a change is accepted.
 */
static void updateSwitches(int group, uint8_t raw){
	uint8_t old = switchMatrix[group];
	uint8_t on = raw & switchSample1[group] & switchSample2[group];
	uint8_t off = raw | switchSample1[group] | switchSample2[group];
	uint8_t state = (old | on) & off;
	uint8_t changed = state ^ old;
	switchSample2[group] = switchSample1[group];
	switchSample1[group] = raw;
	switchMatrix[group] = state;
	for (int i = 0; changed; i++, changed >>= 1){
		if (changed & 1){
			uint8_t number = group*8 + i + 1;
			bool closed = (state >> i) & 1;
			addChangedSwitch(number | (closed ? 0x80 : 0x00));
			checkSolenoidHWRules(number, closed);
		}
	}
}

/*
 * 0 = open, 1 = closed, 2 = there is no such switch
 */
uint8_t getSwitch(uint8_t Switch) {
	if (Switch < 1 || Switch > NUMBEROFSWITCHES)
		return 2;
	Switch--;
	return (switchMatrix[Switch / 8] >> (Switch % 8)) & 1;
}

void readDirectSwitches (){
	uint8_t data = pinGet(DIR1) | (pinGet(DIR2)<<1) | (pinGet(DIR3)<<2) | (pinGet(DIR4)<<3) | (pinGet(DIR5)<<4) | (pinGet(DIR6)<<5) | (pinGet(DIR7)<<6) | (pinGet(DIR8)<<7);
	updateSwitches(8, data ^ 0xFF);
}

void readFlipperSwitches (){
	uint8_t data = pinGet(LREOS) | (pinGet(LRFL)<<1) | (pinGet(LLEOS)<<2) | (pinGet(LLFL)<<3) | (pinGet(ULEOS)<<4) | (pinGet(ULFL)<<5) | (pinGet(UREOS)<<6) | (pinGet(URFL)<<7);
	updateSwitches(9, data ^ 0xFF);
}

void readFliptronicSwitches (){
	if(enableFliptronics){
		pinOn(RW);
		switchDataToInput();
		pinOff(SNDEN);
		setAdd(0x14); // fliptronics board
		busDelay();
		uint8_t data = getData() ^ 0xff;
		setAdd(0x00);
		pinOff(RW);
		busDelay();
		switchDataToOutput();
		pinOn(SNDEN);
		updateSwitches(10, data);
	}
}

void setSWCOL (uint8_t data){
	portWrite(GPIOA, data, 0x00FF & ~data);
}

uint8_t readSWROW (){
	uint8_t data = pinGet(SWROW1) | (pinGet(SWROW2)<<1) | (pinGet(SWROW3)<<2) | (pinGet(SWROW4)<<3) | (pinGet(SWROW5)<<4) | (pinGet(SWROW6)<<5) | (pinGet(SWROW7)<<6) | (pinGet(SWROW8)<<7);
	return data ^ 0xFF;
}

void readSwitchMatrix (){
	static int SwColIndex = 0;
	if ((SwColIndex & 1) == 0) {
		setSWCOL(1<<(SwColIndex>>1));
	} else {
		updateSwitches(SwColIndex>>1, readSWROW());
		setSWCOL(0);
	}
	SwColIndex++;
	if (SwColIndex == 16)
		SwColIndex = 0;
}

/*
 * The host reads the state of all switches after INIT, so forget everything that
 * happened before.
 */
void switchMatrixInit(){
	uint32_t primask = enterCritical();
	chgSwIdx = chgSwBufIdx;
	for (int i = 0; i < SWITCHMATRIXBYTES; i++)
		reportedSwitches[i] = switchMatrix[i];
	leaveCritical(primask);
}

/*
 * Bit 0-6 = number of the switch, bit 7 = closed, 127 = no change
 */
uint8_t getNextChangedSwitch() {
	uint8_t ret = NOCHANGE;
	uint32_t primask = enterCritical();
	while (ret == NOCHANGE && chgSwIdx != chgSwBufIdx){
		uint8_t event = changedSwitchBuf[chgSwIdx++];
		if (chgSwIdx == CHANGEDSWITCHBUFFERSIZE)
			chgSwIdx = 0;
		uint8_t number = (event & 0x7F) - 1;
		uint8_t closed = event >> 7;
		if (((reportedSwitches[number / 8] >> (number % 8)) & 1) != closed)
			ret = event;
	}
	// changes that did not fit into the buffer
	for (int i = 0; ret == NOCHANGE && i < SWITCHMATRIXBYTES; i++){
		uint8_t changed = switchMatrix[i] ^ reportedSwitches[i];
		if (changed){
			int bit = __builtin_ctz(changed);
			ret = (i*8 + bit + 1) | (((switchMatrix[i] >> bit) & 1) << 7);
		}
	}
	if (ret != NOCHANGE){
		uint8_t number = (ret & 0x7F) - 1;
		reportedSwitches[number / 8] ^= 1 << (number % 8);
	}
	leaveCritical(primask);
	return ret;
}
