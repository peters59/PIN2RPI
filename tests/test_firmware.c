/*
 * Tests of the firmware on the PC. The real sources in stm32f4_src/src are
 * compiled together with a simulation of the pins and of the latches on the
 * driver boards. The bytes are those that MPF (platforms/lisy/lisy.py) sends.
 * Interrupt timing, USB and the hardware itself are not covered.
 */
#include <stdio.h>
#include <string.h>
#include "stm32f4xx.h"
#include "stm32_pin.h"
#include "stm32_usb_cdc.h"
#include "main.h"
#include "lisy.h"

GPIO_TypeDef simPort[5];
IWDG_TypeDef simIwdg;
DBGMCU_TypeDef simDbg;
void TIM2_IRQHandler();
#ifdef ORIGINAL
void parseLisy(uint8_t interface, uint8_t* buf);
#endif

/* ---- simulated board ---- */
static bool pins[PIN_ANZ];
static uint8_t sw[11];						// closed switches: 0-7 matrix, 8 direct, 9 flipper, 10 fliptronics
static uint8_t latch[8];					// 1-8,9-16,17-24,25-32,WPC95 flipper,fliptronics,aux,GI
static uint8_t lampRow, lampCol, lampSeen[8];
static uint8_t snd[64]; static int nSnd;
static uint8_t tx[4096]; static int nTx;
static int blankedErrors;

static uint8_t dataBus(){
	uint32_t e = GPIOE->ODR;
	return (e>>15&1) | (e>>13&1)<<1 | (e>>10&1)<<2 | (e>>12&1)<<3 | (e>>11&1)<<4 | (e>>14&1)<<5 | (GPIOB->ODR>>10&1)<<6 | (e>>8&1)<<7;
}
static uint8_t addrBus(){ return GPIOD->ODR >> 8 & 0x1F; }

static void setPin(PIN_NAME_t p, bool v){
	bool rising = v && !pins[p], falling = !v && pins[p];
	pins[p] = v;
	if (rising && !pins[PWREN]){
		if (p == SOL2) latch[0] = dataBus();
		if (p == SOL4) latch[1] = dataBus();
		if (p == SOL3) latch[2] = dataBus();
		if (p == SOL1) latch[3] = dataBus();
		if (p == SW_JMP_1) latch[4] = dataBus();
		if (p == TRIAC) latch[7] = dataBus();
		if (p == LMP_ROW) lampRow = dataBus();
		if (p == LMP_COL) lampCol = dataBus();
	}
	if (rising && p == DIS_STROBE && !pins[DISEN]) latch[6] = dataBus();
	if (falling && p == WDEN && !pins[SNDEN]){
		if (addrBus() == 0x14) latch[5] = dataBus() ^ 0xFF;
		if (addrBus() == 0x1C && nSnd < 64) snd[nSnd++] = dataBus();
	}
	if (rising && p == BLANK)				// drivers get enabled: nothing may be on
		for (int i = 0; i < 8; i++) if (latch[i]) blankedErrors++;
}
void pinOn(PIN_NAME_t p){ setPin(p, true); }
void pinOff(PIN_NAME_t p){ setPin(p, false); }
void pinToggle(PIN_NAME_t p){ setPin(p, !pins[p]); }
void portWrite(GPIO_TypeDef* port, uint16_t s, uint16_t r){ port->ODR = (port->ODR & ~r) | s; }
int pinGet(PIN_NAME_t p){
	static const uint8_t flip[8] = {LREOS,LRFL,LLEOS,LLFL,ULEOS,ULFL,UREOS,URFL};
	int closed = 0;
	if (p >= D0 && p <= D7) closed = pins[RW] && !pins[SNDEN] && addrBus() == 0x14 ? sw[10] >> p & 1 : 0;
	else if (p >= SWROW1 && p <= SWROW8){
		for (int c = 0; c < 8; c++)
			if (GPIOA->ODR >> c & 1) closed |= sw[c] >> (p - SWROW1) & 1;
	}
	else if (p >= DIR1 && p <= DIR8) closed = sw[8] >> (p - DIR1) & 1;
	else for (int i = 0; i < 8; i++) if (flip[i] == p) closed = sw[9] >> i & 1;
	return !closed;
}
void pinInit(void){}
void USB_VCP_DataTx(uint8_t v){ if (nTx < (int)sizeof tx) tx[nTx++] = v; }
int USB_CDC_SendString(char *p, int e){ while (*p) USB_VCP_DataTx(*p++); if (e == NULLBYTE) USB_VCP_DataTx(0); return 0; }
void USB_CDC_Init(void){}
int USB_CDC_GetStatus(void){ return 0; }
void I2C_Slave_Init(uint8_t a){ (void)a; }
void I2C_Slave_WriteByte(uint8_t a, uint8_t w){ (void)a; (void)w; }
void I2C_SendString(char *p){ (void)p; }

/* ---- helpers ---- */
static int total, failed; static bool ok; static char why[200];
#define CHECK(c) do { if (ok && !(c)) { ok = false; snprintf(why, sizeof why, "line %d: %s", __LINE__, #c); } } while (0)

static void packet(const uint8_t* b, int n){
#ifdef ORIGINAL
	uint8_t buf[128] = {0}; memcpy(buf, b, n); parseLisy(USB, buf);
#else
	for (int i = 0; i < n; i++) lisyReceive(USB, b[i]);
#endif
}
#define SEND(...) do { const uint8_t b_[] = {__VA_ARGS__}; packet(b_, sizeof b_); } while (0)
static uint8_t last(){ return nTx ? tx[nTx-1] : 0xEE; }

static void lampSample(){
	for (int c = 0; c < 8; c++) if (pins[BLANK] && lampCol == 1 << c) lampSeen[c] = lampRow;
}
static void ms(int n){ for (int i = 0; i < n*20; i++){ TIM2_IRQHandler(); lampSample(); } }
static void msAlive(int n){ while (n > 0){ SEND(101); ms(n > 100 ? 100 : n); n -= 100; } }
static bool coil(int n){ n--; return pins[BLANK] && (latch[n/8] >> (n%8) & 1); }
static int onTime(int n, int t){ int c = 0; while (t--){ ms(1); c += coil(n); } return c; }
static void closeSw(int n, bool c){ n--; if (c) sw[n/8] |= 1<<(n%8); else sw[n/8] &= ~(1<<(n%8)); }
static uint8_t poll(){ nTx = 0; SEND(41); return last(); }
static bool anything(){ for (int i = 0; i < 8; i++) if (latch[i]) return true; return false; }

static void start(){
	memset(sw, 0, sizeof sw); ms(10);
	SEND(100); ms(5); nTx = 0; nSnd = 0; ms(20); nSnd = 0;
	memset(lampSeen, 0, sizeof lampSeen);
}
#define MPFRULE(coil,s1,s2,p,pw,hold,f1,f2) SEND(60,coil,s1,s2,0,p,pw,hold,f1,f2,0)

/* ---- tests ---- */
static void t_poweron(){			// first test, nothing has been initialised yet
	memset(latch, 0xA5, sizeof latch);		// random content after power up
	blankedErrors = 0;
	ms(50); CHECK(!pins[BLANK]);
	SEND(21,1); ms(5); CHECK(!pins[BLANK]);
	SEND(100); CHECK(last() == 0);
	ms(5); CHECK(pins[BLANK]); CHECK(blankedErrors == 0); CHECK(!anything());
}
static void t_watchdog(){
	SEND(21,3); ms(10); CHECK(coil(3));
	ms(900); CHECK(coil(3));
	ms(200); CHECK(!coil(3)); CHECK(!pins[BLANK]); CHECK(!anything());
	ms(3000); CHECK(!pins[BLANK]);
}
static void t_watchdog_again(){
	ms(1500);
	for (int i = 0; i < 3; i++){		// must work every time, not only once after INIT
		SEND(21,3); ms(10); CHECK(coil(3));
		ms(1200); CHECK(!coil(3)); CHECK(!anything());
	}
}
static void t_watchdog_report(){
	SEND(101); CHECK(last() == 0);
	ms(1500);
	SEND(101); CHECK(last() == 1);
	SEND(101); CHECK(last() == 0);
}
static void t_watchdog_resume(){	// host was only busy: rules, lamps and settings are still valid
	SEND(24,1,35); SEND(11,5); MPFRULE(2,12,0,20,255,0,1,0);
	ms(1500); CHECK(!anything());
	memset(lampSeen,0,sizeof lampSeen);
	SEND(101); ms(40);
	CHECK(lampSeen[0] == 0x10);
	SEND(23,1); CHECK(onTime(1,100) == 35);
	closeSw(12,true); CHECK(onTime(2,60) == 20);
}
static void t_watchdog_held_flipper(){
	MPFRULE(33,79,0,20,255,255,3,0);
	closeSw(79,true); ms(50); CHECK(coil(33));
	ms(1200); CHECK(!coil(33));
	SEND(101); ms(200); CHECK(!coil(33));	// button still pressed: only a new press fires
	closeSw(79,false); ms(20); closeSw(79,true); ms(30); CHECK(coil(33));
}
static void t_watchdog_garbage(){	// unknown bytes are no sign of a working host
	SEND(21,3); ms(10);
	for (int i = 0; i < 15; i++){ SEND(200); ms(100); }
	CHECK(!coil(3));
}
static void t_hw_watchdog(){
	simIwdg.KR = 0; ms(1); CHECK(simIwdg.KR == 0xAAAA);
}
static void t_pulse(){
	SEND(24,7,30); SEND(25,7,60); SEND(23,7); CHECK(onTime(7,200) == 30);
	SEND(23,7); ms(31); SEND(23,7); int off = 0; while (off < 200 && !coil(7)){ ms(1); off++; }
	CHECK(off >= 58 && off <= 61);
	SEND(24,20,255); SEND(23,20); CHECK(onTime(20,400) == 255);
}
static void t_enable_keeps_pulse_time(){	// MPF sends the pulse time only once
	SEND(24,4,10); SEND(21,4); msAlive(2000); CHECK(coil(4));
	SEND(22,4); ms(2); CHECK(!coil(4)); ms(100);
	SEND(23,4); CHECK(onTime(4,300) == 10);
}
static void t_disable_during_pulse(){
	SEND(24,4,200); SEND(23,4); ms(10); CHECK(coil(4)); SEND(22,4); ms(1); CHECK(onTime(4,300) == 0);
}
static void t_pwm(){
	SEND(26,9,20,255,64); CHECK(onTime(9,20) == 20); CHECK(onTime(9,160) == 40);
	SEND(22,9); ms(2); CHECK(onTime(9,50) == 0);
}
static void t_all_coils(){
	for (int n = 1; n <= 56; n++){
		SEND(25,n,20); SEND(24,n,15); SEND(23,n);
		int on = 0; for (int i = 0; i < 60; i++){ ms(1); on += coil(n);
			for (int m = 1; m <= 56; m++) if (m != n) CHECK(!coil(m)); }
		if (on != 15 && ok){ ok = false; snprintf(why, sizeof why, "coil %d was on for %d ms instead of 15", n, on); }
	}
}
static void t_coil_status(){
	nTx = 0; SEND(20,3); CHECK(nTx == 1 && last() == 0);
	SEND(21,3); ms(1); nTx = 0; SEND(20,3); CHECK(nTx == 1 && last() == 1);
	nTx = 0; SEND(20,57); CHECK(nTx == 1 && last() == 2);
}
static void t_bounds(){
	SEND(24,0,9); SEND(25,255,9); SEND(23,0); SEND(23,57); SEND(21,200); SEND(22,101); SEND(11,0); SEND(11,255); SEND(12,200);
	MPFRULE(0,1,0,20,255,0,1,0); MPFRULE(200,1,0,20,255,0,1,0);
	ms(60); CHECK(!anything());
}
static void t_flipper_rule(){
	SEND(25,33,20); SEND(25,34,20);
	MPFRULE(33,79,0,20,255,0,3,0);		// power winding, MPF set_pulse_on_hit_and_release_rule
	MPFRULE(34,79,0,20,255,255,3,0);	// hold winding, ..._enable_and_release_rule
	ms(20); CHECK(!coil(33) && !coil(34));
	closeSw(79,true);
	int d = 0; while (!coil(33) && d < 50){ ms(1); d++; } CHECK(d <= 5);
	CHECK(coil(34)); CHECK(onTime(33,100) == 19);
	msAlive(3000); CHECK(coil(34) && !coil(33));
	closeSw(79,false); ms(5); CHECK(!coil(34) && !coil(33));
	closeSw(79,true); ms(30); CHECK(coil(34));
	closeSw(79,false); ms(60);
	closeSw(79,true); ms(8); closeSw(79,false); ms(5); CHECK(!coil(33) && !coil(34));	// short tap
}
static void t_flipper_rule_removed(){	// ball over while the button is held
	MPFRULE(34,79,0,20,255,255,3,0);
	closeSw(79,true); ms(40); CHECK(coil(34));
	MPFRULE(34,0,0,0,0,0,0,0); ms(2); CHECK(!coil(34));
	closeSw(79,false); ms(20); closeSw(79,true); CHECK(onTime(34,100) == 0);
}
static void t_sling_rule(){
	SEND(25,10,40);
	MPFRULE(10,26,0,20,255,0,1,0);
	closeSw(26,true); CHECK(onTime(10,200) == 20);
	closeSw(26,false); CHECK(onTime(10,100) == 0);
	for (int i = 0; i < 3; i++){ closeSw(26,true); int t = onTime(10,60); closeSw(26,false); t += onTime(10,60); CHECK(t == 20); }
	closeSw(25,true); closeSw(27,true); CHECK(onTime(10,60) == 0);	// neighbours
}
static void t_inverted_rule(){		// example of the LISY documentation: sw2 inverted switches off when it closes
	MPFRULE(25,5,0x80|6,100,255,64,3,2);
	closeSw(5,true); ms(20); CHECK(coil(25));
	closeSw(6,true); ms(5); CHECK(onTime(25,100) == 0);
	closeSw(6,false); ms(10); CHECK(onTime(25,50) == 0);
}
static void t_switch_events(){
	for (int n = 1; n <= 80; n++){
		closeSw(n,true); ms(6); uint8_t e = poll();
		if (ok && e != (0x80|n)){ ok = false; snprintf(why, sizeof why, "switch %d closed reported as 0x%02x", n, e); }
		CHECK(poll() == 127);
		closeSw(n,false); ms(6); CHECK(poll() == n); CHECK(poll() == 127);
	}
}
static void t_simultaneous(){
	closeSw(1,true); closeSw(3,true); closeSw(8,true); ms(6);
	CHECK(poll() == 0x81); CHECK(poll() == 0x83); CHECK(poll() == 0x88); CHECK(poll() == 127);
}
static void t_switch_overflow(){	// nothing gets lost if the host is slow
	for (int r = 0; r < 7; r++){ for (int n = 1; n <= 80; n++) closeSw(n, r%2 == 0); msAlive(10); }
	bool st[128] = {0}; uint8_t e; int c = 0;
	while ((e = poll()) != 127 && c++ < 1000) st[e & 127] = e >> 7;
	for (int n = 1; n <= 80; n++) CHECK(st[n]);
}
static void t_bounce(){
	for (int i = 0; i < 6; i++){ closeSw(65, i%2 == 0); ms(1); }
	closeSw(65,true); ms(10);
	CHECK(poll() == 0xC1); CHECK(poll() == 127);
	closeSw(20,true); ms(4); closeSw(20,false); ms(6);			// short hit of a target
	CHECK(poll() == 0x94); CHECK(poll() == 20);
}
static void t_switch_status(){
	for (int n = 1; n <= 80; n++) closeSw(n,true);
	ms(10);
	for (int n = 1; n <= 80; n++){ nTx = 0; SEND(40,n); CHECK(nTx == 1 && last() == 1); }
	SEND(40,0); CHECK(last() == 2); SEND(40,89); CHECK(last() == 2);
}
static void t_fliptronics_switches(){
	SEND(25,41,20); ms(10); while (poll() != 127);
	closeSw(88,true); ms(6); CHECK(poll() == (0x80|88));
	SEND(24,41,12); SEND(23,41); CHECK(onTime(41,50) == 12);
}
static void t_combined_packet(){
	const uint8_t b[] = {11,1, 24,5,12, 23,5, 11,2, 41, 101};
	nTx = 0; packet(b, sizeof b);
	CHECK(nTx == 2 && tx[0] == 127 && tx[1] == 0);
	CHECK(onTime(5,60) == 12); CHECK(lampSeen[0] == 0x03);
}
static void t_split_packet(){
	SEND(24,5); ms(1); SEND(12); SEND(23); ms(1); SEND(5); CHECK(onTime(5,60) == 12);
}
static void t_broken_command(){		// host restarted in the middle of a command
	SEND(60,1,2); ms(200); nTx = 0; SEND(100); CHECK(nTx == 1 && last() == 0);
	SEND(52,1,0,'a'); ms(200); nTx = 0; SEND(100); CHECK(nTx == 1 && last() == 0);
}
static void t_skip_texts(){
	const uint8_t b[] = {30,3,21,1,21, 52,1,0,'x','.','w','a','v',0, 53,0,0,0, 13,0,1,0,9,2,21,3, 101};
	nTx = 0; packet(b, sizeof b); CHECK(nTx == 1 && last() == 0); ms(5); CHECK(!anything());
	uint8_t l[300]; memset(l, 21, sizeof l); l[0] = 31; l[1] = 255; l[257] = 101;
	nTx = 0; packet(l, 128); packet(l+128, 130); CHECK(nTx == 1 && last() == 0); ms(5); CHECK(!anything());
}
static void t_sound(){
	SEND(50,1,42); ms(5); CHECK(nSnd == 1 && snd[0] == 42);
	nSnd = 0; SEND(54,1,20); ms(5); CHECK(nSnd == 3 && snd[0] == 0x79 && snd[1] == 20 && snd[2] == (20^0xFF));
	nSnd = 0; SEND(51,1); ms(5); CHECK(nSnd == 1 && snd[0] == 0);
}
static void t_lamps(){
	SEND(11,1); SEND(11,64); SEND(11,65); SEND(11,72); ms(40);
	CHECK(lampSeen[0] == 1 && lampSeen[7] == 0x80 && latch[7] == 0x81);
	nTx = 0; SEND(10,64); CHECK(last() == 1); SEND(10,63); CHECK(last() == 0);
	SEND(12,64); SEND(12,65); ms(40); CHECK(lampSeen[7] == 0 && latch[7] == 0x80);
}
static void t_mpf_start(){			// info requests of the MPF start sequence
	nTx = 0; SEND(0); CHECK(!memcmp(tx,"PIN2RPI",8)); nTx = 0; SEND(2); CHECK(!memcmp(tx,"0.09",5));
	SEND(3); CHECK(last() == 73); SEND(4); CHECK(last() == 56); SEND(9); CHECK(last() == 89);
	SEND(6); CHECK(last() == 0); SEND(19); CHECK(last() == 0);
	nTx = 0; SEND(7,0); CHECK(nTx == 2);
	for (int n = 0; n < 89; n++){ nTx = 0; SEND(40,n); CHECK(nTx == 1 && last() == (n ? 0 : 2)); }
}

#define T(f) {#f, f}
int main(){
	static const struct { const char* n; void (*f)(); } tests[] = {
		T(t_poweron), T(t_watchdog), T(t_watchdog_again), T(t_watchdog_report), T(t_watchdog_resume),
		T(t_watchdog_held_flipper), T(t_watchdog_garbage), T(t_hw_watchdog),
		T(t_pulse), T(t_enable_keeps_pulse_time), T(t_disable_during_pulse), T(t_pwm), T(t_all_coils), T(t_coil_status), T(t_bounds),
		T(t_flipper_rule), T(t_flipper_rule_removed), T(t_sling_rule), T(t_inverted_rule),
		T(t_switch_events), T(t_simultaneous), T(t_switch_overflow), T(t_bounce), T(t_switch_status), T(t_fliptronics_switches),
		T(t_combined_packet), T(t_split_packet), T(t_broken_command), T(t_skip_texts), T(t_sound), T(t_lamps), T(t_mpf_start) };
	for (unsigned i = 0; i < sizeof tests / sizeof *tests; i++){
		if (i) start();
		ok = true; tests[i].f(); total++; if (!ok) failed++;
		printf("%s %-28s %s\n", ok ? "ok  " : "FAIL", tests[i].n, ok ? "" : why);
		fflush(stdout);
	}
	printf("%d tests, %d failed\n", total, failed);
	return failed != 0;
}
