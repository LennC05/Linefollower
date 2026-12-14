# Gebruiksaanwijzing – Line Follower

Deze handleiding legt uit hoe je de line follower gebruikt: de batterij opladen of vervangen, verbinden via Bluetooth, de commando's, kalibreren, de ingestelde parameters en de start/stop-knop. De robot werkt met een Arduino Nano Every, een Pololu QTR-8A sensor, een TB6612FNG H-brug, twee N20-motoren (6 V, 500 RPM) en een 2S LiPo van 7,4 V (850 mAh). De communicatie loopt via een HC-08 Bluetooth-module (BLE).

## 1. Veiligheid

- Laad een LiPo nooit onbewaakt en altijd op een brandveilige ondergrond.
- Gebruik een LiPo niet meer als hij bol staat, beschadigd of warm is.
- Laat de batterij niet onder 6,0 V komen. Stop met rijden bij ongeveer 7,0 V.
- Sluit de batterij nooit kort en let op de polariteit van de connector (rood is plus).
- Zet de hoofdschakelaar uit voor je aan de bedrading werkt of de robot via USB programmeert. Sluit USB en batterij niet tegelijk aan.

## 2. Batterij opladen of vervangen

### Opladen

1. Zet de hoofdschakelaar uit.
2. Koppel de batterij los van de robot (Tamiya-connector) en haal hem uit de klittenbandhouder.
3. Sluit hem aan op een LiPo-balanslader. Gebruik de rode hoofdconnector (2 draden) voor de laadstroom en de balanceerconnector (3 draden) zodat de lader beide cellen apart bewaakt. Laad niet enkel via de hoofdconnector als de lader niet kan balanceren.
4. Kies op de lader LiPo en 2S (7,4 V). Laad met maximaal 1C, dus ongeveer 0,8 A. Veiliger is 0,4 A.
5. Laad op een brandveilige ondergrond (keramische tegel of LiPo-zak) en blijf in de buurt.
6. Is de batterij vol (8,4 V, dus 4,2 V per cel), koppel hem dan los van de lader.

### Spanning controleren

Meet met een multimeter op gelijkspanning (V DC) over de rode en zwarte draad van de hoofdconnector.

| Spanning | Betekenis |
| --- | --- |
| 8,3 – 8,4 V | vol |
| ongeveer 7,6 V | half vol |
| 7,0 V of lager | leeg, opladen |
| onder 6,0 V | te diep ontladen, batterij is beschadigd |

Via de balanceerconnector meet je elke cel apart. Bij een volle batterij is dat ongeveer 4,2 V per cel, met een verschil van hoogstens 0,05 V tussen de cellen.

### Vervangen

1. Zet de hoofdschakelaar uit.
2. Koppel de Tamiya-connector los en haal de oude batterij uit de robot.
3. Plaats een batterij van hetzelfde type (2S LiPo, 7,4 V) en zet hem vast met het klittenband. Leg de kabels weg van de wielen.
4. Controleer de polariteit, sluit de batterij aan en zet de hoofdschakelaar aan.

### Bewaren

Bewaar de batterij voor langere tijd op ongeveer 3,8 V per cel (7,6 V), bij voorkeur met de storage-stand van de lader.

## 3. Draadloze communicatie

De HC-08 is een BLE-module (Bluetooth Low Energy). Hij verschijnt niet in de gewone Bluetooth-instellingen van je telefoon en je koppelt hem daar ook niet. Je verbindt via een BLE-app. De module praat met de Arduino aan 9600 baud. Elk commando moet eindigen met CR+LF (hex 0D 0A).

### Smartphone (iPhone, getest met LightBlue)

1. Zet de hoofdschakelaar aan. Het ledje van de HC-08 knippert: de module wacht op een verbinding.
2. Open de gratis app LightBlue en scan naar apparaten. Kies de HC-08. Staat hij als unnamed in de lijst, houd de telefoon dan vlak bij de robot en kies het apparaat met het sterkste signaal, of kijk welk apparaat verdwijnt als je de robot uitzet.
3. Na het verbinden brandt het ledje van de HC-08 continu.
4. Open de service FFE0 en daarin de characteristic FFE1.
5. Tik op Listen for notifications en zet het formaat op UTF-8 String. Hier komen de antwoorden van de robot binnen.
6. Stuur een commando met Write new value. Kies het formaat Hex en typ het commando als hex, gevolgd door 0D 0A (zie de tabel bij de commando's).

Het nieuwste bericht staat bovenaan, dus lees de antwoorden van onder naar boven. Een antwoord kan in stukken van maximaal 20 tekens binnenkomen.

Op Android kan een BLE-terminal-app zoals Serial Bluetooth Terminal gebruikt worden, waar je het regeleinde op CR+LF zet en gewone tekst typt (niet getest met deze robot).

### Laptop

De eenvoudigste manier is USB. Zet de hoofdschakelaar uit, steek de USB-kabel in de Arduino Nano Every en open de seriële monitor van de Arduino IDE met regeleinde Both NL & CR. Zet daarvoor bovenaan het programma de regels `#define SerialPort Serial` en `#define Baudrate 115200` en upload opnieuw. Voor draadloos verbinden met een laptop heb je een BLE-terminal nodig die de service FFE0/FFE1 ondersteunt.

## 4. Commando's

Een commando bestaat uit een commandowoord, eventueel gevolgd door argumenten gescheiden door een spatie, en eindigt met CR+LF. De robot antwoordt na een `set` met `ok`.

| Commando | Uitleg | Bereik / eenheid |
| --- | --- | --- |
| `debug` | Toont eenmalig de status, de parameters en de grootste rekentijd. Er is geen on/off: het commando geeft één keer de waardes. |  |
| `start` | Start de robot. Werkt enkel na het kalibreren. |  |
| `stop` | Stopt de robot. |  |
| `set cycle <µs>` | Cyclustijd van de regelaar | 1000 tot 1000000 µs, standaard 10000 |
| `set power <0..255>` | Basissnelheid (PWM) | 0 tot 255 |
| `set diff <0..1>` | Verdeling van de bijsturing over de wielen | 0 tot 1 |
| `set kp <waarde>` | Proportionele versterking | 0 of hoger |
| `set ki <waarde>` | Integrerende versterking | 0 of hoger, eenheid 1/s |
| `set kd <waarde>` | Differentiërende versterking | 0 of hoger, eenheid s |
| `set dfilter <waarde>` | Filter op de D-term, 1 is geen filter | 0,01 tot 1 |
| `set lost <waarde>` | Drempel voor lijn kwijt: de robot stopt als de donkerste sensor boven deze waarde meet | 0 tot 1000, standaard 700 |
| `set invl <0/1>` | Draairichting van de linkermotor omkeren | 0 of 1 |
| `set invr <0/1>` | Draairichting van de rechtermotor omkeren | 0 of 1 |
| `set flip <0/1>` | Links en rechts van de sensor omwisselen | 0 of 1 |
| `calibrate white` | Kalibreert alle sensoren op wit |  |
| `calibrate black` | Kalibreert alle sensoren op zwart |  |
| `sensors` | Toont de genormaliseerde sensorwaardes, de positie `pos` en de donkerste waarde `dark` |  |

Alle waardes blijven bewaard in het EEPROM-geheugen, ook als je de robot uitzet.

### Hex-codes voor LightBlue

| Commando | Hex |
| --- | --- |
| `debug` | 64 65 62 75 67 0D 0A |
| `start` | 73 74 61 72 74 0D 0A |
| `stop` | 73 74 6F 70 0D 0A |
| `sensors` | 73 65 6E 73 6F 72 73 0D 0A |
| `calibrate white` | 63 61 6C 69 62 72 61 74 65 20 77 68 69 74 65 0D 0A |
| `calibrate black` | 63 61 6C 69 62 72 61 74 65 20 62 6C 61 63 6B 0D 0A |
| `set power 100` | 73 65 74 20 70 6F 77 65 72 20 31 30 30 0D 0A |
| `set kp 1` | 73 65 74 20 6B 70 20 31 0D 0A |
| `set lost 700` | 73 65 74 20 6C 6F 73 74 20 37 30 30 0D 0A |

Voor andere waardes verander je de cijfers: elk cijfer 0 tot 9 heeft hexcode 30 tot 39 en een spatie is 20.

## 5. Kalibratie

Elke sensor van de QTR-8A reageert net iets anders op hetzelfde licht. Bij het kalibreren meet de robot voor elke sensor apart wat wit en wat zwart is. Daarna rekent hij alle sensoren om naar dezelfde schaal, van 0 (zwart) tot 1000 (wit). De waardes worden in het EEPROM bewaard, dus je hoeft niet bij elke start te kalibreren, wel opnieuw als je ondergrond, lijn of sensorhoogte verandert.

1. Zet de robot aan en verbind met de app. De robot moet stilstaan (`stop`).
2. Houd de sensor op rijhoogte, ongeveer 3 mm boven de ondergrond, boven wit papier. Stuur `calibrate white` en wacht op `white done`.
3. Houd de sensor op dezelfde hoogte boven een zwart vlak dat minstens 8 cm breed is, zodat alle acht sensoren op zwart staan. Stuur `calibrate black` en wacht op `black done` en `cal ok`.
4. Controleer met `sensors`: boven wit geeft elke sensor ongeveer 1000. Leg een lijn onder de sensor: de sensor boven de lijn zakt sterk, en `pos` is negatief als de lijn links ligt en positief als hij rechts ligt. Klopt dat teken niet, gebruik dan `set flip 1` (of 0).

Krijg je `cal incomplete`, dan is het verschil tussen wit en zwart bij minstens één sensor te klein. Kalibreer dan opnieuw. Zolang er niet gekalibreerd is, weigert de robot te starten met de melding `calibrate first`.

## 6. Settings

De robot rijdt stabiel met de volgende parameters. Lees ze af met `debug`.

| Parameter | Waarde |
| --- | --- |
| cycle | \[invullen\] µs |
| power | \[invullen\] |
| diff | \[invullen\] |
| kp | \[invullen\] |
| ki | \[invullen\] |
| kd | \[invullen\] |
| dfilter | \[invullen\] |
| lost | \[invullen\] |
| invl / invr | \[invullen\] |
| flip | \[invullen\] |

De sensor OUT1 zit aan de rechterkant van de robot en OUT8 aan de linkerkant, gezien vanaf de achterkant.

## 7. Start/stop-knop en hoofdschakelaar

- **Hoofdschakelaar:** schakelt de voeding van de hele robot aan en uit. Locatie: \[beschrijf de positie op de robot\].
- **Start/stop-knop:** locatie: \[beschrijf de positie op de robot\]. De knop zit tussen pin D2 van de Arduino en GND. Elke druk wisselt tussen start en stop. Als de robot draait, brandt het ledje op de Arduino. Dezelfde functie hebben de commando's `start` en `stop`.
- De robot stopt ook vanzelf als hij de lijn kwijt is. Hij meldt dan `line lost`. Start hem opnieuw met de knop of met `start`.
- Starten lukt enkel na het kalibreren.

## 8. Problemen oplossen

| Probleem | Oplossing |
| --- | --- |
| Geen verbinding in de app | Controleer of het ledje van de HC-08 knippert. Brandt het continu, dan is hij al verbonden met een ander apparaat. Gebruik een BLE-app en geen gewone Bluetooth-koppeling. |
| Commando's geven geen antwoord | Controleer of het regeleinde CR+LF (0D 0A) is en of de notificaties aanstaan. |
| `calibrate first` bij het starten | Kalibreer eerst wit en zwart. |
| Robot stuurt naar de verkeerde kant | Zet `flip` om. |
| Eén wiel draait achteruit bij `start` | Gebruik `set invl 1` of `set invr 1`. |
| Robot waggelt over de lijn | Verlaag `kp` of voeg een kleine `kd` toe. |
| Robot stuurt te laat bij | Verhoog `kp`, of verlaag `power`. |
| Robot stopt meteen met `line lost` | De sensor staat niet boven de lijn, of de kalibratie klopt niet. Controleer met `sensors`. |
| Robot rijdt niet bij `start` | Controleer of `power` hoger dan 0 is. |
