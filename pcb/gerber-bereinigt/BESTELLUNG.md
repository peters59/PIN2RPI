# PIN2RPI V1.1 – Platine bestellen

An den Hersteller geht nur `PIN2RPI-V1.1-R99-gerber.zip`.

| Angabe | Wert |
|---|---|
| Lagen / Material | 2, FR4, 1,6 mm, 35 µm Kupfer |
| Größe | 141,5 x 318,5 mm |
| Kleinster Abstand / Leiterbahn | 0,20 mm / 0,41 mm |
| Kleinste Bohrung / Restring | 0,6 mm / 0,20 mm |
| Schablone | nicht nötig, keine SMD-Teile |

**Text für das Bemerkungsfeld:**
> Board outline is in pin2rpi.GKO, route on line centre. It contains 8 internal cutouts (6 keyhole slots, 2 round holes
> 4.7 mm), non-plated. The holes in pin2rpi-NPTH.drl are non-plated.

| Datei | Inhalt |
|---|---|
| `.GTL` / `.GBL` | Kupfer oben / unten |
| `.GTS` / `.GBS` | Lötstopp oben / unten |
| `.GTO` / `.GBO` | Bestückungsdruck oben / unten |
| `.GKO` | Umriss und Ausschnitte |
| `-PTH.drl` / `-NPTH.drl` | 1018 metallisierte / 4 nicht metallisierte Bohrungen |

## Geändert gegenüber dem Original (`../gerber.zip`)
- **Neu: R99 (1 kΩ)** rechts neben U5, von U5 Pin 9 nach GND. Hält die Treiber gesperrt, solange der STM32 im Reset
  ist. Bauform und Raster (12,7 mm) wie R94, muss bestückt werden.
- Umriss aus Kupfer, Lötstopp und Bestückungsdruck entfernt, Lücken (bis 0,13 mm) geschlossen.
- Lötaugen aus dem Bestückungsdruck entfernt.
- Bohrungen in metallisiert und nicht metallisiert getrennt.
- GTP, GBP (enthielten nur den Umriss), .gpi und .dri weggelassen.

Verglichen mit dem Original: Kupfer und Lötstopp bis auf Umriss und R99 gleich, alle Netze und die 1020 alten Bohrungen
gleich. Weitere Auffälligkeiten der Schaltung (z. B. MAX232) sind nicht behoben, siehe `../schaltplan/README.md`.

Skripte: erst `clean.py`, dann `add_r99.py`; Prüfung mit `verify.py` und `verify_r99.py`.

`vorschau-R99.png`: Ausschnitt mit R99. `vorschau.png`: Kupfer oben, Kupfer unten (von oben gesehen), Bestückungsdruck mit Lötstopp-Öffnungen.
