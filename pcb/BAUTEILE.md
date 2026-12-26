# PIN2RPI V1.1 mit R99 – Bauteile bestellen

Mengen aus den Platinendaten gezählt, Werte aus `READ.ME` des Autors. Für **eine** Platine.
„Bestellen“ enthält bei Kleinteilen etwas Reserve. Dieselbe Liste für Excel: `BAUTEILE.csv`.
Preise, Bestellnummern und Verfügbarkeit sind nicht geprüft. Alles ist bedrahtet, keine SMD-Teile.

## Vor dem Bestellen klären
1. **STM32-Board und DC-DC-Wandler zuerst kaufen** und an der Platine oder am 1:1-Ausdruck anhalten, dann den Rest.
2. **Raspberry Pi:** Laut Platinendaten sitzt er mit der Bauteilseite nach unten. Seine USB- und Netzwerkbuchsen brauchen
   Platz, eine normale Buchsenleiste (8,5 mm) ist dafür vermutlich zu niedrig. Benötigte Höhe am Pi messen.
3. **Enge Bohrungen:** STM32-Leisten 0,91 mm, RN2 0,61 mm. Anschlussmaße im Datenblatt vergleichen.
4. **Stecker:** Polzahl und Polungsstift mit dem Kabelbaum im Gerät vergleichen.
5. **Weglassen, wenn nicht gebraucht:** RS232 (IC5, C36, C41, C44, C46, Stiftleiste) und Display (IC4, Wannenstecker).

## Widerstände
| Pos | Bauteil | Benötigt | Bestellen | Auf der Platine | Nötig | Hinweis |
|---|---|---|---|---|---|---|
| 1 | Widerstand 1 kΩ | 58 | 70 | R12-R26, R43-R83, R97, R99 | ja | Raster 12,7 mm. R99 ist neu und muss bestückt werden |
| 2 | Widerstand 10 kΩ | 2 | 5 | R94, R98 | ja | Raster 12,7 mm |
| 3 | Widerstandsnetzwerk 9 x 1 kΩ, SIL-10 | 1 | 2 | RN2 | ja | Wert steht nicht beim Autor, im WPC-95-Original 1 kΩ. Bohrung nur 0,61 mm: dünne Anschlüsse nötig |

## Kondensatoren
| Pos | Bauteil | Benötigt | Bestellen | Auf der Platine | Nötig | Hinweis |
|---|---|---|---|---|---|---|
| 4 | Keramikkondensator 470 pF | 32 | 40 | C2-C33 | ja | Lochabstand 12,7 mm: axial, oder radial mit gebogenen Drähten |
| 5 | Kondensator 22 nF | 1 | 2 | C1 | ja | Lochabstand 12,7 mm |
| 6 | Keramikkondensator 100 nF | 13 | 20 | bei IC2, bei IC3, bei IC5, bei U1, bei U2, bei U3, bei U4, bei U5, bei U7, bei U12, bei U17, bei U18, bei U20 | ja | Auf der Platine mit B bezeichnet. Lochabstand 12,7 mm |
| 7 | Elko 1 µF | 4 | 4 | C36, C41, C44, C46 | nur RS232 | Nur für RS232 (IC5). Polung beachten |

## Halbleiter
| Pos | Bauteil | Benötigt | Bestellen | Auf der Platine | Nötig | Hinweis |
|---|---|---|---|---|---|---|
| 8 | Diode 1N4148 | 24 | 30 | D1-D18, D22-D27 | ja | Polung: Ring wie Aufdruck |
| 9 | Transistor 2N3904 | 1 | 2 | Q1 | ja | Auf der Platine unbeschriftet, im Original 2N3904. Anschlussfolge E-B-C an Loch 1-2-3 prüfen |

## ICs
| Pos | Bauteil | Benötigt | Bestellen | Auf der Platine | Nötig | Hinweis |
|---|---|---|---|---|---|---|
| 10 | Komparator LM339N | 6 | 7 | U2, U4, U16-U19 | ja | – |
| 11 | 74LS14 | 1 | 2 | U5 | ja | LS-Typ verwenden |
| 12 | 74LS240 | 1 | 2 | U12 | ja | – |
| 13 | 74LS244 | 2 | 3 | U1, U7 | ja | – |
| 14 | 74LS245 | 1 | 2 | U3 | ja | – |
| 15 | 4050 | 3 | 4 | IC1-IC3 | ja | An 5 V nur knapp für 3,3-V-Signale spezifiziert, siehe Schaltplan-README |
| 16 | 4050 | 1 | 1 | IC4 | nur Display | Nur für Punktmatrix-Display am Stecker DISPLAY |
| 17 | ULN2803A | 1 | 2 | U20 | ja | – |
| 18 | MAX232 | 1 | 1 | IC5 | nur RS232 | Weglassen: 5-V-Ausgang liegt direkt am Pi (nur 3,3 V) |

## IC-Sockel
| Pos | Bauteil | Benötigt | Bestellen | Auf der Platine | Nötig | Hinweis |
|---|---|---|---|---|---|---|
| 19 | IC-Sockel DIP-14 | 7 | 7 | U2, U4, U16-U19, U5 | empfohlen | – |
| 20 | IC-Sockel DIP-16 | 4 | 4 | IC1-IC4 | empfohlen | IC4 nur für Display |
| 21 | IC-Sockel DIP-18 | 1 | 1 | U20 | empfohlen | – |
| 22 | IC-Sockel DIP-20 | 4 | 4 | U1, U3, U7, U12 | empfohlen | – |

## Steckverbinder
| Pos | Bauteil | Benötigt | Bestellen | Auf der Platine | Nötig | Hinweis |
|---|---|---|---|---|---|---|
| 23 | Stiftleiste 9-polig 2,54 mm mit Rastlasche | 3 | 3 | J206, J207, J209 | ja | Polungsstift nach Kabelbaum ziehen |
| 24 | Stiftleiste 12-polig 2,54 mm mit Rastlasche | 1 | 1 | J205 | ja | Polungsstift nach Kabelbaum ziehen |
| 25 | Stiftleiste 13-polig 2,54 mm mit Rastlasche | 1 | 1 | J212 | ja | Polungsstift nach Kabelbaum ziehen |
| 26 | Stiftleiste 14-polig 2,54 mm mit Rastlasche | 1 | 1 | J208 | ja | Polungsstift nach Kabelbaum ziehen |
| 27 | Stiftleiste 7-polig 3,96 mm | 1 | 1 | J210 | ja | Stromversorgung. Pin 2 ist der Polungsstift (KEY) |
| 28 | Stiftleiste 2 x 17, 2,54 mm | 2 | 2 | J202, J211 | ja | Mit Wanne nur, wenn der Platz reicht. Pin 1 beachten |
| 29 | Stiftleiste 2 x 13, 2,54 mm | 1 | 1 | J204 | je nach Gerät | EXTENDED, nur wenn im Gerät ein Kabel dafür vorhanden ist |
| 30 | Wannenstecker 2 x 7, 2,54 mm | 1 | 1 | DISPLAY | nur Display | Nur für Display direkt am Pi |
| 31 | Stiftleiste 1 x 4, 2,54 mm | 1 | 1 | SWD | optional | Nur für ST-Link |
| 32 | Stiftleiste 1 x 3, 2,54 mm | 1 | 1 | RS232 | nur RS232 | – |
| 33 | Buchsenleiste 2 x 16, 2,54 mm | 1 | 1 | MCU_H1 | ja | Für STM32-Board. Bohrung nur 0,91 mm: Leiste mit flachen, dünnen Anschlüssen |
| 34 | Buchsenleiste 2 x 18, 2,54 mm | 1 | 1 | MCU_H2 | ja | wie 2 x 16 |
| 35 | Buchsenleiste 2 x 12, 2,54 mm | 1 | 1 | MCU_H3 | ja | wie 2 x 16 |
| 36 | Buchsenleiste 2 x 20, 2,54 mm, hohe Bauform | 1 | 1 | RPI | ja | Der Pi sitzt mit der Bauteilseite nach unten. Höhe erst am Pi messen: USB-Buchsen sind rund 16 mm hoch |

## Module
| Pos | Bauteil | Benötigt | Bestellen | Auf der Platine | Nötig | Hinweis |
|---|---|---|---|---|---|---|
| 37 | Kurzhubtaster 6 x 6 mm | 1 | 1 | DFU | ja | – |
| 38 | DC-DC-Wandler XL4015 5 A | 1 | 1 | DCDC | ja | Vor dem Einbau auf 5,0 V einstellen. Lochabstand auf der Platine 20,3 x 50,8 mm nachmessen |
| 39 | STM32F407VGT6-Board von diymore | 1 | 1 | – | ja | Nur dieses Board passt, kein ST Discovery. Leisten 2x16, 2x18 und 2x12 prüfen |
| 40 | Raspberry Pi mit 40-poliger Leiste | 1 | 1 | – | falls nicht vorhanden | Pi 5 nur mit eigenem Netzteil. SD-Karte dazu |

## Zubehör
| Pos | Bauteil | Benötigt | Bestellen | Auf der Platine | Nötig | Hinweis |
|---|---|---|---|---|---|---|
| 41 | USB-Kabel Pi zu STM32-Board | 1 | 1 | – | ja | Buchse am Board vorher ansehen. Bei eigenem Pi-Netzteil 5-V-Ader trennen |
| 42 | Stiftleiste 1 x 4 für DC-DC-Wandler | 1 | 1 | – | ja | Verbindet das Modul mit der Platine |
| 43 | Abstandsbolzen M2,5 mit Schrauben | 4 | 4 | – | ja | Länge passend zur 2x20-Buchsenleiste, für den Pi |
