/*
  Linefollower - finaal programma
  Bord:     Arduino Nano Every
  Sensor:   Pololu QTR-8A, OUT1 (links) tot OUT8 (rechts) op A0 tot A7
  Motoren:  TB6612FNG, motor A = links, motor B = rechts
  Bluetooth: HC-08 op D0/D1 (Serial1)

  Commando's (afsluiten met CR+LF):
    set cycle <us>       cyclustijd in microseconden
    set kp <waarde>      proportioneel
    set ki <waarde>      integrerend (eenheid 1/s)
    set kd <waarde>      differentierend (eenheid s)
    set power <0-255>    basissnelheid
    set diff <0-1>       verdeling van de bijsturing over de wielen
    set dfilter <0.01-1> filter op de D-term (1 = geen filter)
    set lost <0-1000>    drempel voor "lijn kwijt" (genormaliseerd)
    set invl <0/1>       draairichting linkermotor omkeren
    set invr <0/1>       draairichting rechtermotor omkeren
    set flip <0/1>       links en rechts van de sensor omwisselen
    calibrate white      alle sensoren op wit
    calibrate black      alle sensoren op zwart (breed zwart vlak)
    sensors              genormaliseerde waardes en positie tonen
    debug                parameters en rekentijd tonen
    start / stop         robot starten of stoppen (ook met de knop op D2)
*/

#include "SerialCommand.h"
#include "EEPROMAnything.h"

// ---- Communicatie ----
// Testen via USB? Gebruik dan:  #define SerialPort Serial  en  #define Baudrate 115200
#define SerialPort Serial1
#define Baudrate 9600

// ---- Pinnen (zie EPLAN-schema) ----
#define BUTTON 2
#define STBY 4
#define PWMA 5
#define AIN1 7
#define AIN2 8
#define PWMB 6
#define BIN1 11
#define BIN2 12

// ---- Sensor ----
#define SENSOR_COUNT 8
#define SENSOR_PITCH 9.5f   // afstand tussen sensoren in mm, meet na op je sensor
const int sensor[SENSOR_COUNT] = {A0, A1, A2, A3, A4, A5, A6, A7};

// ---- Instellingen ----
#define PARAM_MAGIC 0xA55A
#define DEFAULT_CYCLETIME 10000UL   // us
#define MIN_CYCLETIME 1000UL
#define MAX_CYCLETIME 1000000UL
#define MIN_CAL_DIFF 50             // minimaal verschil tussen zwart en wit
#define CAL_SAMPLES 16
#define LINE_DELAY 30               // ms tussen regels, zodat BLE-pakketjes niet door elkaar lopen

SerialCommand sCmd(SerialPort);

volatile bool run = false;
volatile unsigned long lastButton = 0;
bool lastRun = false;
bool calOk = false;
bool lineLost = false;

unsigned long previous, calculationTime;

long normalised[SENSOR_COUNT];
long darkest = 1000;
float position = 0;

float iTerm = 0, dTerm = 0, lastErr = 0;

struct param_t
{
  unsigned int magic;
  unsigned long cycleTime;
  int black[SENSOR_COUNT];
  int white[SENSOR_COUNT];
  float kp;
  float ki;     // opgeslagen als Ki * cyclustijd in seconden
  float kd;     // opgeslagen als Kd / cyclustijd in seconden
  int power;
  float diff;
  float dFilter;
  int lost;
  byte invLeft;
  byte invRight;
  byte flip;
} params;

void setup()
{
  SerialPort.begin(Baudrate);

  sCmd.addCommand("set", onSet);
  sCmd.addCommand("calibrate", onCalibrate);
  sCmd.addCommand("sensors", onSensors);
  sCmd.addCommand("debug", onDebug);
  sCmd.addCommand("start", onStart);
  sCmd.addCommand("stop", onStop);
  sCmd.setDefaultHandler(onUnknownCommand);

  EEPROM_readAnything(0, params);
  // Leeg of ouder EEPROM: standaardwaardes gebruiken
  if (params.magic != PARAM_MAGIC || params.cycleTime < MIN_CYCLETIME || params.cycleTime > MAX_CYCLETIME)
  {
    setDefaults();
    EEPROM_writeAnything(0, params);
  }
  calOk = checkCalibration();

  pinMode(STBY, OUTPUT);
  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  stopMotors();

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

    /* 1. sensoren uitlezen en normaliseren (0 = zwart, 1000 = wit) */
    for (int i = 0; i < SENSOR_COUNT; i++)
    {
      long value = analogRead(sensor[i]);
      if (calOk)
      {
        long n = map(value, params.black[i], params.white[i], 0, 1000);
        normalised[i] = constrain(n, 0L, 1000L);
      }
      else normalised[i] = 1000;
    }

    /* 2. interpoleren (kwadratisch) */
    int index = 0;
    for (int i = 1; i < SENSOR_COUNT; i++) if (normalised[i] < normalised[index]) index = i;
    darkest = normalised[index];

    if (index == 0) index = 1;
    else if (index == SENSOR_COUNT - 1) index = SENSOR_COUNT - 2;

    long sZero = normalised[index];
    long sMinusOne = normalised[index - 1];
    long sPlusOne = normalised[index + 1];

    float b = ((float) (sPlusOne - sMinusOne)) / 2;
    float a = sPlusOne - b - sZero;

    float offset = 0;
    if (a > 1) offset = -b / (2 * a);              // enkel als het een dal is
    offset = constrain(offset, -1.5f, 1.5f);

    position = (offset + index - (SENSOR_COUNT - 1) / 2.0f) * SENSOR_PITCH;
    if (params.flip) position = -position;

    /* 3. controle: lijn kwijt of niet gekalibreerd? */
    bool active = run && calOk;
    if (active && darkest > params.lost)
    {
      run = false;
      lineLost = true;
      active = false;
    }

    float error = -position;                       // setpoint = 0

    if (active)
    {
      /* 4. pid regeling */
      float output = error * params.kp;

      iTerm += params.ki * error;
      iTerm = constrain(iTerm, -510.0f, 510.0f);
      output += iTerm;

      float dRaw = params.kd * (error - lastErr);
      dTerm += params.dFilter * (dRaw - dTerm);
      output += dTerm;
      lastErr = error;

      output = constrain(output, -510.0f, 510.0f);

      /* 5. aansturen motoren */
      float p = params.power;
      float powerLeft, powerRight;
      if (output >= 0)
      {
        powerRight = constrain(p + params.diff * output, -255.0f, 255.0f);
        powerLeft = constrain(powerRight - output, -255.0f, 255.0f);
        powerRight = powerLeft + output;
      }
      else
      {
        powerLeft = constrain(p - params.diff * output, -255.0f, 255.0f);
        powerRight = constrain(powerLeft + output, -255.0f, 255.0f);
        powerLeft = powerRight - output;
      }
      setMotors((int) powerLeft, (int) powerRight);
    }
    else
    {
      // niet actief: alles op nul, zodat er bij de start geen sprong is
      iTerm = 0;
      dTerm = 0;
      lastErr = error;
      stopMotors();
    }
  }

  unsigned long difference = micros() - current;
  if (difference > calculationTime) calculationTime = difference;

  // Meldingen buiten het cyclische deel
  if (lineLost)
  {
    lineLost = false;
    SerialPort.println("line lost");
  }
  if (run != lastRun) setRun(run);
}

// ---------- Motoren ----------

void driveMotor(uint8_t in1, uint8_t in2, uint8_t pwm, int power)
{
  if (power > 0)
  {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  }
  else if (power < 0)
  {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
  }
  else
  {
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
  }
  int duty = power < 0 ? -power : power;
  analogWrite(pwm, constrain(duty, 0, 255));
}

void setMotors(int left, int right)
{
  digitalWrite(STBY, HIGH);
  driveMotor(AIN1, AIN2, PWMA, params.invLeft ? -left : left);
  driveMotor(BIN1, BIN2, PWMB, params.invRight ? -right : right);
}

void stopMotors()
{
  analogWrite(PWMA, 0);
  analogWrite(PWMB, 0);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, LOW);
  digitalWrite(STBY, LOW);
}

// ---------- Hulpfuncties ----------

void setDefaults()
{
  params.magic = PARAM_MAGIC;
  params.cycleTime = DEFAULT_CYCLETIME;
  for (int i = 0; i < SENSOR_COUNT; i++)
  {
    params.black[i] = 0;
    params.white[i] = 0;      // niet gekalibreerd
  }
  params.kp = 0;
  params.ki = 0;
  params.kd = 0;
  params.power = 0;
  params.diff = 0.5f;
  params.dFilter = 1.0f;
  params.lost = 700;
  params.invLeft = 0;
  params.invRight = 0;
  params.flip = 0;
}

bool checkCalibration()
{
  for (int i = 0; i < SENSOR_COUNT; i++)
  {
    int d = params.white[i] - params.black[i];
    if (d < 0) d = -d;
    if (d < MIN_CAL_DIFF) return false;
  }
  return true;
}

void saveParams()
{
  stopMotors();     // schrijven naar het EEPROM blokkeert even
  EEPROM_writeAnything(0, params);
}

void readAverage(int *target)
{
  long sum[SENSOR_COUNT];
  for (int i = 0; i < SENSOR_COUNT; i++) sum[i] = 0;

  for (int n = 0; n < CAL_SAMPLES; n++)
  {
    for (int i = 0; i < SENSOR_COUNT; i++) sum[i] += analogRead(sensor[i]);
    delay(2);
  }
  for (int i = 0; i < SENSOR_COUNT; i++) target[i] = (int) (sum[i] / CAL_SAMPLES);
}

void printLong(const char *name, long value)
{
  SerialPort.print(name);
  SerialPort.print(": ");
  SerialPort.println(value);
  delay(LINE_DELAY);
}

void printFloat(const char *name, float value)
{
  SerialPort.print(name);
  SerialPort.print(": ");
  SerialPort.println(value, 3);
  delay(LINE_DELAY);
}

// Zet de robot aan of uit en meld dit (niet aanroepen vanuit de interrupt)
void setRun(bool state)
{
  if (state && !calOk)
  {
    state = false;
    SerialPort.println("calibrate first");
  }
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

// ---------- Commando's ----------

void onUnknownCommand(char *command)
{
  SerialPort.print("unknown command: \"");
  SerialPort.print(command);
  SerialPort.println("\"");
}

void onSet()
{
  char *param = sCmd.next();
  char *value = sCmd.next();

  if (param == NULL || value == NULL)
  {
    SerialPort.println("usage: set <param> <value>");
    return;
  }

  float cycleTimeInSec = ((float) params.cycleTime) / 1000000;

  if (strcmp(param, "cycle") == 0)
  {
    unsigned long newCycle = atol(value);
    if (newCycle < MIN_CYCLETIME || newCycle > MAX_CYCLETIME)
    {
      SerialPort.println("cycle: 1000-1000000");
      return;
    }
    float ratio = ((float) newCycle) / ((float) params.cycleTime);
    params.ki *= ratio;
    params.kd /= ratio;
    params.cycleTime = newCycle;
  }
  else if (strcmp(param, "kp") == 0) params.kp = atof(value);
  else if (strcmp(param, "ki") == 0) params.ki = atof(value) * cycleTimeInSec;
  else if (strcmp(param, "kd") == 0) params.kd = atof(value) / cycleTimeInSec;
  else if (strcmp(param, "power") == 0) params.power = constrain(atoi(value), 0, 255);
  else if (strcmp(param, "diff") == 0) params.diff = constrain((float) atof(value), 0.0f, 1.0f);
  else if (strcmp(param, "dfilter") == 0) params.dFilter = constrain((float) atof(value), 0.01f, 1.0f);
  else if (strcmp(param, "lost") == 0) params.lost = constrain(atoi(value), 0, 1000);
  else if (strcmp(param, "invl") == 0) params.invLeft = atoi(value) ? 1 : 0;
  else if (strcmp(param, "invr") == 0) params.invRight = atoi(value) ? 1 : 0;
  else if (strcmp(param, "flip") == 0) params.flip = atoi(value) ? 1 : 0;
  else
  {
    SerialPort.println("unknown parameter");
    return;
  }

  saveParams();
  SerialPort.println("ok");
}

void onCalibrate()
{
  char *param = sCmd.next();

  if (param == NULL)
  {
    SerialPort.println("calibrate black|white");
    return;
  }
  if (run)
  {
    SerialPort.println("stop first");
    return;
  }

  if (strcmp(param, "black") == 0)
  {
    readAverage(params.black);
    SerialPort.println("black done");
  }
  else if (strcmp(param, "white") == 0)
  {
    readAverage(params.white);
    SerialPort.println("white done");
  }
  else
  {
    SerialPort.println("calibrate black|white");
    return;
  }

  calOk = checkCalibration();
  saveParams();
  SerialPort.println(calOk ? "cal ok" : "cal incomplete");
}

void onSensors()
{
  for (int row = 0; row < 2; row++)
  {
    for (int i = row * 4; i < row * 4 + 4; i++)
    {
      SerialPort.print(normalised[i]);
      if (i < row * 4 + 3) SerialPort.print(' ');
    }
    SerialPort.println();
    delay(LINE_DELAY);
  }
  printFloat("pos", position);
  printLong("dark", darkest);
}

void onDebug()
{
  float cycleTimeInSec = ((float) params.cycleTime) / 1000000;

  SerialPort.println(run ? "run: on" : "run: off");
  delay(LINE_DELAY);
  SerialPort.println(calOk ? "cal: ok" : "cal: NOT ok");
  delay(LINE_DELAY);
  printLong("cycle", params.cycleTime);
  printFloat("kp", params.kp);
  printFloat("ki", params.ki / cycleTimeInSec);
  printFloat("kd", params.kd * cycleTimeInSec);
  printLong("power", params.power);
  printFloat("diff", params.diff);
  printFloat("dfilter", params.dFilter);
  printLong("lost", params.lost);
  printLong("invl", params.invLeft);
  printLong("invr", params.invRight);
  printLong("flip", params.flip);
  printLong("calc", calculationTime);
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