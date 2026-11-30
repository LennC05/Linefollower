/*
  Linefollower - basisprogramma
  Bord: Arduino Nano Every

  - seriele commando's inlezen (SerialCommand), zonder de loop te blokkeren
  - instelbare parameters in EEPROM, overleven reset en spanningsloos maken
  - cyclisch deel dat op vaste tijdstippen wordt uitgevoerd (zoals een plc)
  - start/stop via commando en via de knop op D2 (interrupt)

  Commando's (afsluiten met CR+LF):
    set cycle <microseconden>   cyclustijd instellen (bv. set cycle 10000)
    debug                       status, cyclustijd en grootste rekentijd tonen
    start                       robot starten
    stop                        robot stoppen
*/

#include "SerialCommand.h"
#include "EEPROMAnything.h"

// ---- Communicatie ----
// HC-08 hangt op D0/D1 = Serial1. Standaard baudrate van de HC-08 is 9600.
// Testen via USB? Vervang dan door:  #define SerialPort Serial  en  #define Baudrate 115200
#define SerialPort Serial1
#define Baudrate 9600

// ---- Pinnen (zie EPLAN-schema) ----
#define BUTTON 2   // startknop naar GND, INPUT_PULLUP
#define STBY 4     // standby TB6612FNG, LOW = motoren uit

// ---- Cyclustijd in microseconden ----
#define DEFAULT_CYCLETIME 10000UL
#define MIN_CYCLETIME 1000UL
#define MAX_CYCLETIME 1000000UL

SerialCommand sCmd(SerialPort);

volatile bool run = false;
volatile unsigned long lastButton = 0;
bool lastRun = false;
unsigned long previous, calculationTime;

struct param_t
{
  unsigned long cycleTime;
  /* andere parameters die in het eeprom geheugen moeten opgeslagen worden voeg je hier toe ... */
} params;

void setup()
{
  SerialPort.begin(Baudrate);

  sCmd.addCommand("set", onSet);
  sCmd.addCommand("debug", onDebug);
  sCmd.addCommand("start", onStart);
  sCmd.addCommand("stop", onStop);
  sCmd.setDefaultHandler(onUnknownCommand);

  EEPROM_readAnything(0, params);
  // Een leeg EEPROM bevat enkel 0xFF. Zet dan een bruikbare standaardwaarde.
  // Doe dezelfde controle voor elke parameter die je later toevoegt.
  if (params.cycleTime < MIN_CYCLETIME || params.cycleTime > MAX_CYCLETIME)
  {
    params.cycleTime = DEFAULT_CYCLETIME;
    EEPROM_writeAnything(0, params);
  }

  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);          // H-brug in standby: motoren uit

  pinMode(LED_BUILTIN, OUTPUT);     // LED aan = robot draait
  digitalWrite(LED_BUILTIN, LOW);

  pinMode(BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON), onButton, FALLING);

  SerialPort.println("ready");
}

void loop()
{
  sCmd.readSerial();

  unsigned long current = micros();
  if (current - previous >= params.cycleTime)
  {
    previous = current;

    /* code die cyclisch moet uitgevoerd worden programmeer je hier ... */

    /* normaliseren en interpoleren sensor */

    /* pid regeling */

    /* aansturen motoren: enkel als run == true, anders motoren stoppen */
  }

  unsigned long difference = micros() - current;
  if (difference > calculationTime) calculationTime = difference;

  // Status veranderd door de knop? Meld dit buiten het cyclische deel.
  if (run != lastRun) setRun(run);
}

// Zet de robot aan of uit en meld dit (niet aanroepen vanuit de interrupt)
void setRun(bool state)
{
  run = state;
  lastRun = state;
  digitalWrite(LED_BUILTIN, state);
  SerialPort.print("run: ");
  SerialPort.println(state ? "on" : "off");
}

// Interrupt van de knop: wisselt tussen start en stop (met debounce)
void onButton()
{
  unsigned long now = millis();
  if (now - lastButton > 250)
  {
    run = !run;
    lastButton = now;
  }
}

void onUnknownCommand(char *command)
{
  SerialPort.print("unknown command: \"");
  SerialPort.print(command);
  SerialPort.println("\"");
}

void onSet()
{
  char* param = sCmd.next();
  char* value = sCmd.next();

  if (param == NULL || value == NULL)
  {
    SerialPort.println("usage: set <parameter> <value>");
    return;
  }

  if (strcmp(param, "cycle") == 0)
  {
    unsigned long newCycle = atol(value);
    if (newCycle < MIN_CYCLETIME || newCycle > MAX_CYCLETIME)
    {
      SerialPort.println("cycle must be between 1000 and 1000000 us");
      return;
    }
    params.cycleTime = newCycle;
  }
  /* parameters een nieuwe waarde geven via het set commando doe je hier ...
  else if (strcmp(param, "kp") == 0) params.kp = atof(value);
  */
  else
  {
    SerialPort.println("unknown parameter");
    return;
  }

  EEPROM_writeAnything(0, params);
  SerialPort.println("ok");
}

void onDebug()
{
  SerialPort.print("run: ");
  SerialPort.println(run ? "on" : "off");

  SerialPort.print("cycle time: ");
  SerialPort.println(params.cycleTime);

  /* parameters weergeven met behulp van het debug commando doe je hier ... */

  SerialPort.print("calculation time: ");
  SerialPort.println(calculationTime);
  calculationTime = 0;
}

void onStart()
{
  setRun(true);
}

void onStop()
{
  setRun(false);
}
