# Instructable – Line Follower

Lennert Carron – HOGENT synthesisproject

Deze handleiding beschrijft stap voor stap hoe je de line follower bouwt: een robot met Arduino Nano Every, TB6612FNG-motordriver, QTR-8A-sensor, HC-08 Bluetooth-module en twee N20-motoren. Op de testbaan (rondje van 4018 mm) rijdt hij 3 rondjes in 19,41 s, gemiddeld ongeveer 0,62 m/s.

## Bestanden in de repo

- Elektrisch schema (EPLAN): [../technische tekeningen/elektronisch/linefollower schema.pdf]
- Bill of Materials: [bestandsnaam]
- Chassis / onderdelen voor 3D-print: [bestandsnaam .stl]
- Programma: [map/bestandsnaam .ino]
- Datasheets: map [datasheets]

## Stap 1: Onderdelen bestellen

Bestel alles uit de BOM ([bestandsnaam BOM]). Controleer na levering of de onderdelen overeenkomen met de BOM. Belangrijkste onderdelen:

- Arduino Nano Every
- TB6612FNG-motordriver
- QTR-8A-reflectiesensor (8 sensoren, analoog)
- HC-08 Bluetooth-module
- 2 × N20-motor met wiel en motorbeugel, kogelwiel
- LiPo-batterij 7,4 V (2S)
- SPST-schakelaar (BOM nr. 18) als hoofdschakelaar
- drukknop voor de start
- condensator 100 µF / 16 V
- 3 × weerstand 1 kΩ
- gaatjesprint en draad

## Stap 2: Chassis maken

1. Print het chassis met [bestandsnaam .stl] of neem de gaatjesprint als basis.
2. Monteer de twee N20-motoren in de beugels en zet de beugels vast.
3. Zet de wielen op de motoras en monteer het kogelwiel.
4. Controleer of de robot vlak en stabiel staat.
5. Voorzie plaats voor de sensor vooraan en voor de batterij.

## Stap 3: Onderdelen monteren

1. Arduino Nano Every, TB6612FNG en HC-08 op de print.
2. QTR-8A vooraan, met de onderkant ongeveer 2 tot 3 mm boven de ondergrond. Gebruik afstandsstukjes zodat je de hoogte kan aanpassen.
3. Hoofdschakelaar en startknop op een bereikbare plaats.
4. Batterij stevig vastzetten.

## Stap 4: Elektrische verbindingen

Volg het elektrisch schema ([bestandsnaam .pdf]). Houd de batterij tijdens het solderen losgekoppeld.

### Voeding en massa

| Van | Naar |
|---|---|
| Batterij + | hoofdschakelaar, daarna Vin van de Arduino en VM van de TB6612FNG |
| Batterij − | gemeenschappelijk GND-punt |
| GND-punt | GND van Arduino, TB6612FNG, HC-08, QTR-8A, R3 en de startknop |
| Condensator C1 (100 µF / 16 V) | + naar VM, streep (−) naar GND, zo dicht mogelijk bij de TB6612FNG |
| 5V van de Arduino | VCC van TB6612FNG en VCC van QTR-8A |
| 3V3 van de Arduino | VCC van HC-08 |

### Motordriver (TB6612FNG)

| TB6612FNG | Arduino-pin |
|---|---|
| STBY | D4 |
| AIN1 | D7 |
| AIN2 | D8 |
| PWMA | D5 |
| BIN1 | D11 |
| BIN2 | D12 |
| PWMB | D6 |

Motor A op A01 en A02, motor B op B01 en B02. Draait een motor de verkeerde kant op, wissel dan de draden om of keer de richting om in de code. [Vul aan hoe je het gedaan hebt, en wat invl en invr doen.]

### Sensor (QTR-8A)

| QTR-8A | Arduino-pin |
|---|---|
| OUT1 tot OUT8 | A0 tot A7 |
| VCC | 5V |
| GND | GND |
| LEDON | niet aangesloten (leds staan altijd aan) |

### Bluetooth (HC-08)

| HC-08 | Aansluiting |
|---|---|
| VCC | 3V3 |
| GND | GND |
| TXD | D0 (RX van Serial1), rechtstreeks |
| RXD | via R1 (1 kΩ) vanaf D1 (TX van Serial1) |

De Arduino werkt op 5 V en de HC-08 op 3,3 V. Daarom vormen R2 en R3 (elk 1 kΩ, in serie) een spanningsdeler: vanaf het punt na R1 naar GND. Sluit de HC-08 pas aan als de weerstanden goed zitten.

### Startknop

Eén kant op D2, de andere kant op GND. Er is geen weerstand nodig, want de code gebruikt `INPUT_PULLUP`: indrukken geeft LOW.

### Controle zonder batterij

1. Doorgangstest: geen kortsluiting tussen VM en GND, en tussen 5V en GND.
2. Alle GND-punten piepen met elkaar.
3. Polariteit van C1 klopt (streep naar GND).
4. Batterijconnector: + naar de schakelaar, − naar GND.

## Stap 5: Software

1. Installeer de Arduino IDE en de bibliotheek SerialCommands.
2. Kies als board Arduino Nano Every en de juiste COM-poort.
3. Open [map/bestandsnaam .ino]. De HC-08 gebruikt `Serial1` (D0 en D1), `Serial` is de USB-verbinding.
4. Controleer dat de pinnen in de code overeenkomen met de tabellen hierboven.
5. Compileer en upload.

## Stap 6: Onderdelen afzonderlijk testen

Voeg onderdelen één voor één toe: eerst de Arduino alleen, dan de sensor, dan de H-brug en pas daarna de motoren.

1. Sensor: lees A0 tot A7 uit en controleer dat elke sensor verandert tussen wit en zwart.
2. Bluetooth: verbind met de HC-08 en stuur `debug`.
3. Instellingen: controleer dat ze na een herstart bewaard blijven (EEPROM).
4. Startknop: indrukken start of stopt de robot.
5. Motoren: controleer de draairichting van beide motoren en pas die aan indien nodig.
6. Hoofdschakelaar: schakelt de hele robot uit.

## Stap 7: Kalibreren

1. Zet de robot op de witte ondergrond en stuur `calibrate white`.
2. Zet de sensor op de zwarte lijn en stuur `calibrate black`.
3. Controleer met `debug` of de waarden logisch zijn.

## Stap 8: Instellen en rijden

Stuur de parameters via Bluetooth met `set`. Wijzig telkens één parameter, laat de robot stilstaan tijdens het aanpassen en rijd dezelfde baan opnieuw.

Waarden waarmee de robot stabiel rijdt:

| Parameter | Waarde |
|---|---|
| kp | 10 |
| ki | 0 |
| kd | 0,6 |
| power | 230 |
| diff | 1 |
| dfilter | 1 |
| lost | 700 |
| cycle, incl, flip, invl, invr | [lees af met `debug`] |

Start de robot met de startknop of met `start`, stop met `stop`.

## Stap 9: Eindcontrole

1. Alle soldeerverbindingen en kabels stevig, niets raakt de wielen.
2. Batterij en onderdelen goed vast.
3. Afmetingen binnen de opgelegde limieten.
4. Drie rondjes op het parcours zonder fouten.

## Resultaat

3 rondjes van 4018 mm in 19,41 s, ongeveer 0,62 m/s gemiddeld.
