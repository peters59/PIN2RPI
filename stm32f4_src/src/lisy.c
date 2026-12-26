/*
 * lisy.c
 *
 *  Created on: 16.04.2020
 *      Author: jamann
 */

#include "main.h"
#include "lisy.h"
#include "stm32_usb_cdc.h"
#include "stm32_i2c_slave.h"
#include "solenoid.h"
#include "lamps.h"
#include "switches.h"
#include "sound.h"
#include "common.h"

#define LISY_BUFFERSIZE 16						// longer commands (texts) are not supported and only skipped
#define LISY_TIMEOUT_MS 100						// an incomplete command is discarded after this time

typedef struct {
	uint8_t buf[LISY_BUFFERSIZE];
	uint16_t len;								// received bytes, may be more than the size of the buffer
	uint32_t lastByte;
} LISY_RX_t;

static LISY_RX_t lisyRx[LISY_INTERFACES];


void responseString(uint8_t interface, char *ptr){
	switch (interface) {
	case USB:
		USB_CDC_SendString(ptr,NULLBYTE);
	break;
	case I2C:
		I2C_SendString(ptr);
	break;
	default:
	break;
	}
}

void responseByte(uint8_t interface, char byte){
	switch (interface) {
	case USB:
		USB_VCP_DataTx(byte);
	break;
	case I2C:
		I2C_Slave_WriteByte(0x00,byte);
	break;
	default:
	break;
	}
}

/*
 * There is no separator between the commands, so the length has to be known.
 * Returns the complete length including the command byte, 0 if more bytes are
 * needed to calculate it and -1 for an unknown command.
 */
static int commandLength(const LISY_RX_t* rx, uint8_t lastByte){
	switch (rx->buf[0]) {
		case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 8: case 9: case 19:
		case LISY_G_CHANGED_SW:
		case LISY_INIT:
		case LISY_WATCHDOG:
			return 1;
		case LISY_G_DISP_DETAIL:
		case LISY_G_STAT_LAMP: case LISY_S_LAMP_ON: case LISY_S_LAMP_OFF:
		case LISY_G_STAT_SOL: case LISY_S_SOL_ON: case LISY_S_SOL_OFF: case LISY_S_PULSE_SOL:
		case LISY_G_STAT_SW:
		case LISY_S_STOP_SOUND:						// track
			return 2;
		case LISY_S_PULSE_TIME: case LISY_S_RECYCLE_TIME:
		case LISY_S_DISP_PROT:
		case LISY_S_PLAY_SOUND:						// track, sound
		case LISY_S_SET_VOLUME:						// track, volume
			return 3;
		case LISY_S_SOL_PULSE_PWM:
			return 5;
		case LISY_S_SET_HWRULE:
			return 1 + HWRULELENGTH;
		case LISY_FADE_MOD_LIGHTS:					// 2x index, 2x time, count, data
			return rx->len < 6 ? 0 : 6 + rx->buf[5];
		case LISY_S_DISP_0: case LISY_S_DISP_1: case LISY_S_DISP_2: case LISY_S_DISP_3:
		case LISY_S_DISP_4: case LISY_S_DISP_5: case LISY_S_DISP_6:	// length, data
			return rx->len < 2 ? 0 : 2 + rx->buf[1];
		case LISY_S_PLAY_FILE: case LISY_S_TEXT_TO_SPEECH:	// track, option, text, 0
			return (rx->len >= 4 && lastByte == 0) ? rx->len : 0;
		default:
			return -1;
	}
}

static void parseLisy(uint8_t interface, const uint8_t* buf);

void lisyReset(uint8_t interface){
	lisyRx[interface].len = 0;
}

/*
 * Has to be called for every received byte. Commands may be split or combined
 * in any way by the transport. Returns true if a command has been executed.
 */
bool lisyReceive(uint8_t interface, uint8_t byte){
	LISY_RX_t* rx = &lisyRx[interface];
	uint32_t now = msTicks;
	if (rx->len && now - rx->lastByte > LISY_TIMEOUT_MS)
		rx->len = 0;
	rx->lastByte = now;
	if (rx->len < LISY_BUFFERSIZE)
		rx->buf[rx->len] = byte;
	rx->len++;
	int length = commandLength(rx, byte);
	if (length < 0) {								// unknown, try the next byte
		rx->len = 0;
		return false;
	}
	if (length == 0 || rx->len < length)
		return false;
	rx->len = 0;
	setWatchdog();
	parseLisy(interface, rx->buf);
	return true;
}

static void parseLisy(uint8_t interface, const uint8_t* buf){

	switch (buf[0]) {								// execute command if complete
		case 0:										// get connected hardware
			responseString(interface,"PIN2RPI");
			break;
		case 1:										// get firmware version
			responseString(interface,VERSION);
			break;
		case 2:										// get API version
			responseString(interface,LISY_API_VERSION_STR);
			break;
		case 3:										// get number of lamps
			responseByte(interface,NUMBEROFLAMPS + 8 + 1);	// incl. GI. MPF counts from 0, we start at 1
			break;
		case 4:										// get number of solenoids
			responseByte(interface,NUMBEROFSOLENOIDS);
			break;
		case 5:										// get number of sounds
			responseByte(interface,0);
			break;
		case 6:										// get number of displays
			responseByte(interface,NUMBEROFDISPLAYS);
			break;
		case 7:										// Display details: type and length, 0 = no display
			responseByte(interface,0);
			responseByte(interface,0);
			break;
		case 8:										// get game info
			responseString(interface,"");
			break;
		case 9:										// get number of switches
			responseByte(interface,NUMBEROFSWITCHES + 1);		// MPF counts from 0, we start at 1
			break;
		case 10:									// get status of lamp
			responseByte(interface,lampGet(buf[1]));
			break;
		case 11:									// turn on lamp
			lampOn(buf[1]);
			break;
		case 12:									// turn off lamp
			lampOff(buf[1]);
			break;
		case 19:									// get number of modern lights
			responseByte(interface,NUMBEROFMODERNLIGHTS);
			break;
		case 20:									// get status of solenoid
			responseByte(interface,solenoidGet(buf[1]));
			break;
		case 21:									// set solenoid # to on
			solenoidOn(buf[1]);
			break;
		case 22:									// set solenoid # to off
			solenoidOff(buf[1]);
			break;
		case 23:									// pulse solenoid
			solenoidPulse(buf[1]);
			break;
		case 24:									// set solenoid pulse time
			solenoidSetPulseTime(buf[1],buf[2]);
			break;
		case 25:									// set solenoid recycle time
			solenoidSetRecycleTime(buf[1],buf[2]);
			break;
		case 26:									// pulse and enable solenoid with PWM
			solenoidPulseEnable(buf[1],buf[2],buf[3],buf[4]);
			break;
		case 40:									// get status of switch #
			responseByte(interface,getSwitch(buf[1]));
			break;
		case 41:									// get changed switches
			responseByte(interface,getNextChangedSwitch());
			break;
		case 50:									// play sound
			soundCmd(buf[2]);							// buf[1] is the track
			break;
		case 51:									// stop sound
			stopSound();
			break;
		case 54:									// sound volume setting
			setSoundVol(buf[2]);						// buf[1] is the track
			break;
		case 60:									// configure hardware rule for solenoid
			setSolenoidHwRule(buf+1);
			break;
		case 100:									// init
			responseByte(interface,initBoard());
			break;
		case 101:
			responseByte(interface,getWatchdogStatus());
			break;
		default:
			break;
		}
}
