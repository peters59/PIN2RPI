# PIN2RPI V1.1 – Platine bestellen

An den Hersteller geht nur `PIN2RPI-V1.1-gerber-bereinigt.zip`.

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
| `-PTH.drl` / `-NPTH.drl` | 1016 metallisierte / 4 nicht metallisierte Bohrungen |

## Geändert gegenüber dem Original (`../gerber.zip`)
- Umriss aus Kupfer, Lötstopp und Bestückungsdruck entfernt, Lücken (bis 0,13 mm) geschlossen.
- Lötaugen aus dem Bestückungsdruck entfernt.
- Bohrungen in metallisiert und nicht metallisiert getrennt.
- GTP, GBP (enthielten nur den Umriss), .gpi und .dri weggelassen.

Verglichen mit dem Original: Kupfer und Lötstopp bis auf den Umriss gleich, alle Netze und 1020 Bohrungen gleich.
Schaltungsfehler sind nicht behoben, siehe `../schaltplan/README.md` (1k von U5 Pin 9 nach GND von Hand ergänzen).

`vorschau.png`: Kupfer oben, Kupfer unten (von oben gesehen), Bestückungsdruck mit Lötstopp-Öffnungen.
