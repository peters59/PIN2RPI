# PIN2RPI Firmware V0.2 – Änderungen gegenüber V0.1

Stand 26.12.2026. Geprüft mit einer Simulation am PC (`sh tests/run.sh`, 32 Tests), die die Bytes sendet, die MPF
sendet. Für den STM32 übersetzt (GCC 15.2.1, 18,8 kB), aber **nicht auf Hardware getestet.**

## Watchdog
- Löst nach 1 s ohne gültigen Befehl jedes Mal aus. Vorher nur einmal nach INIT.
- Beim Auslösen: BLANKING aktiv, alle Treiber-Latches auf 0, alle Spulen aus.
- Meldet sich der Host wieder, gehen die Ausgänge wieder in Betrieb. Lampen, Spulenzeiten und Hardware-Regeln bleiben
  erhalten, weil MPF sie nicht erneut sendet. Spulen bleiben aus, bis ein neuer Befehl oder Tastendruck kommt.
- Der nächste Watchdog-Befehl (101) antwortet einmalig mit 1. MPF schreibt dann eine Warnung ins Log.
- Vor dem ersten INIT bleiben alle Ausgänge gesperrt. Freigabe erst, nachdem alle Latches gelöscht sind.
- Zusätzlich läuft der Hardware-Watchdog des STM32 (34-94 ms). Er startet den Controller neu, falls die Firmware hängt.

## Spulen und Hardware-Regeln
- Spulen 33-56 (WPC-95-Flipper, Fliptronics, Aux 8) werden bei Benutzung aktiviert. Aux 8 wurde nie ausgegeben.
- Regeln (Befehl 60) nach LISY-Format: Abschalten beim Loslassen, invertierte Schalter, eine Regel pro Spule.
- Wird eine Regel bei gedrücktem Flipperknopf gelöscht, geht die Spule aus.
- Ein-/Ausschalten einer Spule überschreibt die eingestellte Pulszeit nicht mehr.
- Ungültige Spulen- und Lampennummern werden ignoriert. Vorher wurde fremder Speicher überschrieben.

## Schalter
- Geschlossene Schalter werden mit der richtigen Nummer gemeldet (vorher um 1 zu niedrig).
- Gleichzeitige Änderungen gehen nicht mehr verloren, auch nicht bei vollem Puffer.
- Entprellung: 3 gleiche Abtastungen (2-3 ms).
- Befehl 40 antwortet mit 0/1/2. Vorher kam die Bitmaske, MPF bricht bei Werten über 2 ab.

## Protokoll
- Mehrere Befehle pro USB-Paket und geteilte Befehle funktionieren. Unvollständige Befehle verfallen nach 100 ms.
- Sound: Die Track-Nummer wurde als Sound-Nummer verwendet.
- Befehl 20 (Spulenstatus), 5, 7 und 8 antworten jetzt.
- Gemeldete Anzahl: 73 Lampen und 89 Schalter. MPF zählt ab 0, die Platine ab 1; sonst wären Lampe 64, die GI
  (65-72) und Schalter 88 nicht nutzbar. Displays: 0, weil keine angesteuert werden.
- I2C: Befehle mit Parameter 0 wurden zerteilt, Antworten ab der falschen Stelle gelesen (nicht in den Tests enthalten).

## Pins und Bus
- USB hat PA9 umkonfiguriert. Dort liegt SNDEN, also die Freigabe für Sound und Fliptronics.
- Daten werden vor und nach dem Strobe rund 0,3 µs stabil gehalten, Ports ohne Read-Modify-Write geschrieben.

## Build
- `powershell -ExecutionPolicy Bypass -File build.ps1` erzeugt `build/PIN2RPI.bin`, `.hex` und `.elf`. Der Compiler
  wird in `..\arm-gcc` oder im PATH gesucht, sonst mit `-Gcc <bin-Ordner>` angeben.
- Neues Linker-Skript `stm32f407vg.ld`, alles liegt zusammenhängend ab 0x08000000. `LinkerScript.ld` ist unverändert.
- USB-Wartezeiten (3 µs bis 50 ms) waren leere Schleifen, die der Compiler bei Optimierung entfernt. Behoben.
- `USB_CDC_STATUS` war in jeder Datei neu definiert, das lehnen aktuelle GCC-Versionen ab.
- USB-Puffer werden jetzt ausdrücklich als nicht ausgerichtet gelesen und geschrieben.

## Offen
- Laufzeit des Timer-Interrupts auf dem STM32 nicht gemessen.
- GI nur ein/aus, kein Dimmen.
- Lautstärke wird unverändert mit 0x79 gesendet. Ob das zur jeweiligen Sound-Platine passt, ist nicht geprüft.
- EOS-Schalter: Laut LISY-Protokoll schaltet Flag 2 ab, wenn der Schalter inaktiv wird. MPF beschreibt es umgekehrt.
  Für WPC-Flipper mit Haltewicklung die Regel ohne EOS verwenden.

## Vor dem ersten Test
1. R99 bestücken (Platine aus `pcb/gerber-bereinigt`), sonst 1 kΩ von U5 Pin 9 nach GND einlöten. In Reset und DFU-Modus ist PC8 offen, dann sind die Treiber freigegeben.
   Das kann die Firmware nicht verhindern.
2. Flashen und erste Tests nur mit abgeschalteter Spulenspannung (Spulensicherungen ziehen).
3. `build/PIN2RPI.bin` an Adresse 0x08000000 schreiben, z. B. mit STM32CubeProgrammer.
4. Dann den Watchdog prüfen: Lampe einschalten, USB abziehen, sie muss nach 1 s ausgehen.
