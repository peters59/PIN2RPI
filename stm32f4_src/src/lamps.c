/*
 * lamps.c
 *
 *  Created on: 15.04.2020
 *      Author: jamann
 */

#include "main.h"
#include "lamps.h"

#define NUMBEROFLAMPBYTES ((NUMBEROFLAMPS / 8) + 1)

uint8_t lampMatrix[NUMBEROFLAMPBYTES] = {};


// 1-64 = lamp matrix, 65-72 = GI strings and relays of the triac latch
static bool lampExists(uint8_t Lamp) {
	return Lamp >= 1 && Lamp <= NUMBEROFLAMPS + 8;
}

void lampOn(uint8_t Lamp) {
	if (!lampExists(Lamp))
		return;
	Lamp--;
	lampMatrix[Lamp / 8] |= 1<<(Lamp % 8);
}

void lampOff(uint8_t Lamp) {
	if (!lampExists(Lamp))
		return;
	Lamp--;
	lampMatrix[Lamp / 8] &= ~(1<<(Lamp % 8));
}

uint8_t lampGet(uint8_t Lamp) {
	if (!lampExists(Lamp))
		return 2;
	Lamp--;
	return (lampMatrix[Lamp / 8] >> (Lamp % 8)) & 1;
}

void clearLampMatrix (){
	pinOff(PWREN);
	setGroup(LMP_COL,0x00);
	setGroup(LMP_ROW,0x00);
	pinOn(PWREN);
}

void setLampMatrix (){
	static uint8_t lampCol = 0;
	lampCol++;                                      // prepare for next lamp column
	if (lampCol == 8){                              // max column reached?
		lampCol = 0;
	}
	pinOff(PWREN);
	setGroup(LMP_ROW,boardRunning() ? lampMatrix[lampCol] : 0);
	setGroup(LMP_COL,boardRunning() ? (1<<lampCol) : 0);
	pinOn(PWREN);
}

void setGI(){
	pinOff(PWREN);
	setGroup(TRIAC,boardRunning() ? lampMatrix[8] : 0);
	pinOn(PWREN);
}

void lampMatrixInit(){
	for (int i = 0; i < NUMBEROFLAMPBYTES; i++){
		lampMatrix[i] = 0;
	}

}
