# PIN2RPI V1.1 – rekonstruierter Schaltplan

Stand 26.12.2026. Aus den Gerber- und Bohrdaten von https://github.com/lucky01/PIN2RPI (AGPL-3.0) abgeleitet.
**Kein Originalplan des Autors**, nicht an einer echten Platine nachgemessen.

| Datei | Inhalt |
|---|---|
| `PIN2RPI-Schaltplan.pdf` | Schaltplan zum Ansehen/Drucken (Übersicht + 5 Blätter A3) |
| `PIN2RPI.kicad_pro` / `.kicad_sch` | KiCad-10-Projekt |
| `netzliste.csv` | Alle Netze mit ihren Anschlüssen (Trennzeichen `;`) |
| `werkzeuge/` | Skripte der Rekonstruktion (Pfade zeigen auf das damalige Arbeitsverzeichnis) |

## Was geprüft ist
- KiCad-Netzliste gegen Gerber-Netze: 885 Pins, 294 Netze, keine Abweichung (mit R99). ERC: 0 Verstöße (alle Pins sind
  als "passiv" definiert, der ERC prüft also keine Ausgangskonflikte).
- Versorgungspins aller ICs liegen auf den richtigen Netzen.
- J202, J205, J206, J208 und J211 wurden mit dem Williams-Plan 16-10296 (WPC-95 CPU) verglichen.
- Jeder in der Firmware benutzte STM32-Pin führt zur passenden Schaltung.

## Was angenommen ist
- MCU-Board: "STM32F407VGT6 diymore" (Leisten 32/36/24 Pins), Pinliste von stm32-base.org.
  Ein ST-Discovery-Board passt **nicht**.
- Bauteilwerte aus der README des Repos. RN2 ist dort nicht genannt (Original RP1: 1k).
- Q1 ist auf der Platine unbeschriftet; im Original ein 2N3904. Pinfolge vor dem Einbau prüfen.
- Namen `CB_*` und `MCU_H*` sind von mir vergeben.

## Auffälligkeiten (aus dem Plan abgeleitet, nicht gemessen)
1. **BLANKING beim Einschalten:** PC8 geht ohne Pull-Widerstand auf U5.9 (74LS14). Ist der STM32 im Reset,
   liest ein offener LS-Eingang High, BLANKING wird Low und gibt die Treiber frei. Deren Latches können dann
   zufällige Zustände haben. Behoben mit R99 (1k von U5.9 nach GND) in
   `../gerber-bereinigt`. Auf Platinen nach dem Original-Gerber von Hand ergänzen.
2. **MAX232 (IC5):** Ausgang R1OUT (5V-Pegel) geht direkt auf GPIO15 des Raspberry Pi (nur 3,3V verträglich).
   IC5 nicht bestücken, wenn RS232 nicht gebraucht wird.
3. **4050 an 5V:** CD4050 verlangt an 5V rund 3,5V für High, STM32 und Pi liefern 3,3V. Betrifft IC1-IC4,
   also auch die Strobes für Spulen und Lampen. Mit TTL-kompatiblen Pegelwandlern wäre es sicherer
   (anderes Pinout, kein 1:1-Tausch).
4. **Versorgung:** Die 5V entstehen per DC-DC aus den 12V von J210 (LM7812 im Power Driver Board, etwa 1A)
   und speisen auch den Pi. Für einen Raspberry Pi 5 ist das zu wenig, er braucht ein eigenes Netzteil.
   Dann dürfen die beiden 5V-Quellen nicht über die Pi-Leiste verbunden sein.
   Auch das USB-Kabel verbindet sie: Auf dem diymore-Board liegt USB-5V direkt auf der 5V-Schiene. Im Kabel
   dann die 5V-Ader trennen.
5. **DFU-Taster:** Er legt BOOT1 auf GND. BOOT1 ist auf dem diymore-Board mit PB2 (PWREN) verbunden.
   Im Betrieb nicht drücken.
6. **Komparatoren:** Die LM339-Ausgänge haben keine Pull-ups auf der Platine; die Firmware muss die internen
   Pull-ups einschalten (V0.1 tut das).
