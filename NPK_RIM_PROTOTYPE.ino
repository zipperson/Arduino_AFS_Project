#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include <IRremote.h>

// LCD: I2C address 0x27, 16 columns, 2 rows
LiquidCrystal_I2C lcd(0x27, 16, 2);

// RE and DE pins set the RS485 module to Receiver/Transmitter mode
#define RE 8
#define DE 7

#define sensorPin A0

// Solenoid Pins (Arduino Mega)
const int SolN  = 48;  // BLUE BREADBOARD
const int SolP  = 52;  // RED BREADBOARD
const int SolK  = 53;  // GREEN BREADBOARD
const int SolWt = 50;  // WHITE BREADBOARD
const int SolMx = 51;  // YELLOW BREADBOARD

// Status LEDs
const int redLED_N    = 22;
const int redLED_P    = 30;
const int redLED_K    = 38;

const int greenLED_N  = 24;
const int greenLED_P  = 32;
const int greenLED_K  = 40;

const int yellowLED_N = 26;
const int yellowLED_P = 34;
const int yellowLED_K = 42;

// NPK running totals / computed averages
int total_n  = 0;
int total_p  = 0;
int total_k  = 0;

int cvalue_n = 0;
int cvalue_p = 0;
int cvalue_k = 0;

// Modbus RTU requests for reading NPK values
const byte nitro[] = { 0x01, 0x03, 0x00, 0x1E, 0x00, 0x01, 0xE4, 0x0C };
const byte phos[]  = { 0x01, 0x03, 0x00, 0x1F, 0x00, 0x01, 0xB5, 0xCC };
const byte pota[]  = { 0x01, 0x03, 0x00, 0x20, 0x00, 0x01, 0x85, 0xC0 };

byte values[11];  // buffer for sensor response

// RS485 Modbus serial on pins 10/11
SoftwareSerial mod(10, 11);

// IR Receiver
const int IR_RECEIVE_PIN = 45;
IRrecv irrecv(IR_RECEIVE_PIN);
decode_results ir_results;

// IR Keys
const unsigned long IR_KEY1      = 0xFF30CF;
const unsigned long IR_KEY2      = 0xFF18E7;
const unsigned long IR_KEY3      = 0xFF7A85;
const unsigned long IR_KEY4      = 0xFF10EF;
const unsigned long IR_KEY5      = 0xFF38C7;
const unsigned long IR_KEY6      = 0xFF5AA5;
const unsigned long IR_KEY7      = 0xFF42BD;
const unsigned long IR_KEY8      = 0xFF4AB5;
const unsigned long IR_KEY9      = 0xFF52AD;
const unsigned long IR_KEY0      = 0xFF6897;
const unsigned long IR_KEY_PLUS  = 0xFFA857;
const unsigned long IR_KEY_MINUS = 0xFFE01F;

// Calibration + Flow
const float CALIB_N   = 0;
const float CALIB_P   = 0;
const float CALIB_K   = 0;
const float FLOW_RATE = 5.1;  // ml/sec

String plantType      = "";
long userInputArea    = 0;
long userInputPlant   = 0;
bool isInputArea      = true; // true = entering area, false = selecting plant
int isMoisture        = 1;

// ------------------ Function Prototypes ------------------
void ProcessPlant();
int resetSolenoidValves(int arg);

void lcdPrintPlant();
void addDigit(int digit);
void deleteLastDigit();

void getNPKReading(int *N, int *P, int *K);

void openSolenoidValve_N(int reading, int *timeDelay);
void openSolenoidValve_P(int reading, int *timeDelay);
void openSolenoidValve_K(int reading, int *timeDelay);

void openCloseValve(int Sol, int tdelay);

void statusLights_N(int function_actual, int function_needed);
void statusLights_P(int function_actual, int function_needed);
void statusLights_K(int function_actual, int function_needed);

void greenlight_N();
void greenlight_P();
void greenlight_K();

float getN_PercentagePerHectare(int actual);
float getP_PPM_Per_Hectare(int actual);
float getK_PPM_Per_Hectare(int actual);

int  openSolenoidValve_Water(int waterDelay);
void openSolenoidValve_FertilizeChamber();

int  calculateTime(float remainingvolume_ml);

byte nitrogen();
byte phosphorous();
byte potassium();

// =========================================================
// SETUP
// =========================================================
void setup() {
  Serial.begin(4800);
  mod.begin(4800);

  irrecv.enableIRIn();

  pinMode(RE, OUTPUT);
  pinMode(DE, OUTPUT);

  pinMode(SolN, OUTPUT);
  pinMode(SolP, OUTPUT);
  pinMode(SolK, OUTPUT);
  pinMode(SolWt, OUTPUT);
  pinMode(SolMx, OUTPUT);

  pinMode(redLED_N, OUTPUT);
  pinMode(greenLED_N, OUTPUT);
  pinMode(yellowLED_N, OUTPUT);

  pinMode(redLED_P, OUTPUT);
  pinMode(greenLED_P, OUTPUT);
  pinMode(yellowLED_P, OUTPUT);

  pinMode(redLED_K, OUTPUT);
  pinMode(greenLED_K, OUTPUT);
  pinMode(yellowLED_K, OUTPUT);

  resetSolenoidValves(1);

  lcd.init();
  lcd.backlight();

  lcd.print("Welcome to the...");
  lcd.setCursor(0, 1);
  lcd.print("AFS!");
  delay(5000);

  lcd.clear();
  lcd.print("Input Area (sqm): ");
}

// =========================================================
// LOOP
// =========================================================
void loop() {
  if (irrecv.decode(&ir_results)) {
    unsigned long ir_Code = ir_results.value;

    switch (ir_Code) {

      case IR_KEY_PLUS:
        if (isInputArea) {
          isInputArea = false;
          Serial.println("Input turned off");

          lcd.clear();
          lcd.print("Area confirmed:");
          lcd.setCursor(0, 1);
          lcd.print(userInputArea);

          delay(6000);
          lcd.clear();
          lcd.print("Input plant:");
        }
        break;

      case IR_KEY_MINUS:
        if (isInputArea) {
          deleteLastDigit();
        }
        break;

      case IR_KEY1:
        if (isInputArea) {
          addDigit(1);
        } else {
          userInputPlant = 1;
          plantType = "Kangkong";
          ProcessPlant();
        }
        break;

      case IR_KEY2:
        if (isInputArea) {
          addDigit(2);
        } else {
          userInputPlant = 2;
          plantType = "Tomatoes";
          ProcessPlant();
        }
        break;

      case IR_KEY3:
        if (isInputArea) {
          addDigit(3);
        } else {
          userInputPlant = 3;
          plantType = "Squash";
          ProcessPlant();
        }
        break;

      case IR_KEY4:
        if (isInputArea) {
          addDigit(4);
        } else {
          userInputPlant = 4;
          plantType = "Eggplant";
          ProcessPlant();
        }
        break;

      case IR_KEY5:
        if (isInputArea) {
          addDigit(5);
        } else {
          userInputPlant = 5;
          plantType = "Bell Pepper";
          ProcessPlant();
        }
        break;

      case IR_KEY6:
        if (isInputArea) {
          addDigit(6);
        } else {
          userInputPlant = 6;
          plantType = "Local Okra";
          ProcessPlant();
        }
        break;

      case IR_KEY7:
        if (isInputArea) addDigit(7);
        break;

      case IR_KEY8:
        if (isInputArea) addDigit(8);
        break;

      case IR_KEY9:
        if (isInputArea) addDigit(9);
        break;

      case IR_KEY0:
        if (isInputArea) addDigit(0);
        break;
    }

    irrecv.resume();
  }
}

// =========================================================
// MAIN PROCESS
// =========================================================
void ProcessPlant() {
  // NOTE: These "req" constants are currently unused in your logic
  int reqN = 663, reqP = 497, reqK = 398;

  int readN = 0, readP = 0, readK = 0;
  int timeDelayN = 0, timeDelayP = 0, timeDelayK = 0;

  lcdPrintPlant();
  getNPKReading(&readN, &readP, &readK);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Releasing NPK");
  lcd.setCursor(0, 1);

  openSolenoidValve_N(readN, &timeDelayN);
  openSolenoidValve_P(readP, &timeDelayP);
  openSolenoidValve_K(readK, &timeDelayK);

  int waterDelay = timeDelayN + timeDelayP + timeDelayK;
  openSolenoidValve_Water(waterDelay);
  openSolenoidValve_FertilizeChamber();
}

int resetSolenoidValves(int arg) {
  if (arg == 1) {
    digitalWrite(SolN, HIGH);
    digitalWrite(SolP, HIGH);
    digitalWrite(SolK, HIGH);
    digitalWrite(SolWt, HIGH);
    digitalWrite(SolMx, HIGH);
    Serial.println("Reset Solenoid Valves");
  } else {
    digitalWrite(SolN, LOW);
    digitalWrite(SolP, LOW);
    digitalWrite(SolK, LOW);
    digitalWrite(SolWt, LOW);
    digitalWrite(SolMx, LOW);
  }
  return 0;
}

// =========================================================
// LCD + INPUT
// =========================================================
void lcdPrintPlant() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Set to:");
  lcd.setCursor(0, 1);
  lcd.print(plantType);
  delay(3000);
}

void addDigit(int digit) {
  userInputArea = userInputArea * 10 + digit;
  Serial.println(userInputArea);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Input Area: ");
  lcd.setCursor(0, 1);
  lcd.print(userInputArea);
}

void deleteLastDigit() {
  if (isInputArea) {
    userInputArea = userInputArea / 10;
    Serial.println(userInputArea);

    lcd.clear();
    lcd.print("Input Area: ");
    lcd.setCursor(0, 1);
    lcd.print(userInputArea);
  }
}

// =========================================================
// SENSOR READING
// =========================================================
void getNPKReading(int *N, int *P, int *K) {
  int num_readings = 0;

  // Reset totals each time you take a fresh average
  total_n = 0;
  total_p = 0;
  total_k = 0;

  lcd.clear();
  lcd.print("Getting Average...");
  lcd.setCursor(0, 1);
  lcd.print("Reading NPK!");

  for (int i = 1; i <= 60; i++) {  // 60 cycles
    byte valN = nitrogen();
    delay(250);

    byte valP = phosphorous();
    delay(250);

    byte valK = potassium();
    delay(250);

    delay(500);

    total_n += valN;
    total_p += valP;
    total_k += valK;

    num_readings++;
    Serial.println(num_readings);
  }

  if (num_readings > 0) {
    cvalue_n = total_n / num_readings;
    cvalue_p = total_p / num_readings;
    cvalue_k = total_k / num_readings;

    Serial.print("Value of N: ");
    Serial.println(cvalue_n);
    Serial.print("Value of P: ");
    Serial.println(cvalue_p);
    Serial.print("Value of K: ");
    Serial.println(cvalue_k);

    lcd.clear();
    lcd.print("Showing values!");
    delay(2000);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("N:");
    lcd.print(cvalue_n);

    lcd.setCursor(8, 0);
    lcd.print("P:");
    lcd.print(cvalue_p);

    lcd.setCursor(0, 1);
    lcd.print("K:");
    lcd.print(cvalue_k);

    delay(8000);
    lcd.clear();
  }

  *N = cvalue_n;
  *P = cvalue_p;
  *K = cvalue_k;
}

// =========================================================
// SOLENOID CONTROL
// =========================================================
void openSolenoidValve_N(int reading, int *timeDelay) {
  float tempN_percentage   = reading / 10000.0;           // mg/kg → %
  float actualN_percentage = tempN_percentage - CALIB_N;  // calibrated
  float ifert_per_hectare  = getN_PercentagePerHectare((int)actualN_percentage);

  Serial.print("N% = ");
  Serial.println(actualN_percentage);

  Serial.print("N/hec = ");
  Serial.println(ifert_per_hectare);

  float f_RequiredN = 0;
  if (ifert_per_hectare > 0) {
    f_RequiredN = userInputArea * ifert_per_hectare / 10000.0;
    lcd.print((int)f_RequiredN);
    lcd.print(" ");

    *timeDelay = calculateTime(f_RequiredN);

    statusLights_N((int)actualN_percentage, (int)ifert_per_hectare);
    openCloseValve(SolN, *timeDelay);
    greenlight_N();
  }
}

void openSolenoidValve_P(int reading, int *timeDelay) {
  float temp_ppm  = reading;           // 1 mg/kg = 1 ppm
  float actual_ppm = temp_ppm - CALIB_P;
  float ifert_per_hectare = getP_PPM_Per_Hectare((int)actual_ppm);

  Serial.print("P ppm = ");
  Serial.println(actual_ppm);

  Serial.print("P ppm/hec = ");
  Serial.println(ifert_per_hectare);

  float f_RequiredP = 0;
  if (ifert_per_hectare > 0) {
    f_RequiredP = userInputArea * ifert_per_hectare / 10000.0;
    lcd.print((int)f_RequiredP);
    lcd.print(" ");

    *timeDelay = calculateTime(f_RequiredP);

    statusLights_P((int)actual_ppm, (int)ifert_per_hectare);
    openCloseValve(SolP, *timeDelay);
    greenlight_P();
  }
}

void openSolenoidValve_K(int reading, int *timeDelay) {
  float temp_ppm  = reading;
  float actual_ppm = temp_ppm - CALIB_K;
  float ifert_per_hectare = getK_PPM_Per_Hectare((int)actual_ppm);

  Serial.print("K ppm = ");
  Serial.println(actual_ppm);

  Serial.print("K ppm/hec = ");
  Serial.println(ifert_per_hectare);

  float f_RequiredK = 0;
  if (ifert_per_hectare > 0) {
    f_RequiredK = userInputArea * ifert_per_hectare / 10000.0;
    lcd.print((int)f_RequiredK);
    lcd.print(" ");

    *timeDelay = calculateTime(f_RequiredK);

    statusLights_K((int)actual_ppm, (int)ifert_per_hectare);
    openCloseValve(SolK, *timeDelay);
    greenlight_K();
  }
}

void openCloseValve(int Sol, int tdelay) {
  digitalWrite(Sol, LOW);
  Serial.print("Valve opening for (ms): ");
  Serial.println(tdelay);

  delay(tdelay);

  digitalWrite(Sol, HIGH);
}

// =========================================================
// STATUS LIGHTS
// =========================================================
void statusLights_N(int function_actual, int function_needed) {
  if (function_actual < function_needed) {
    digitalWrite(redLED_N, HIGH);
    digitalWrite(greenLED_N, LOW);
    digitalWrite(yellowLED_N, LOW);
  } else if (function_actual > function_needed) {
    digitalWrite(redLED_N, LOW);
    digitalWrite(greenLED_N, LOW);
    digitalWrite(yellowLED_N, HIGH);
  }
}

void statusLights_P(int function_actual, int function_needed) {
  if (function_actual < function_needed) {
    digitalWrite(redLED_P, HIGH);
    digitalWrite(greenLED_P, LOW);
    digitalWrite(yellowLED_P, LOW);
  } else if (function_actual > function_needed) {
    digitalWrite(redLED_P, LOW);
    digitalWrite(greenLED_P, LOW);
    digitalWrite(yellowLED_P, HIGH);
  }
}

void statusLights_K(int function_actual, int function_needed) {
  if (function_actual < function_needed) {
    digitalWrite(redLED_K, HIGH);
    digitalWrite(greenLED_K, LOW);
    digitalWrite(yellowLED_K, LOW);
  } else if (function_actual > function_needed) {
    digitalWrite(redLED_K, LOW);
    digitalWrite(greenLED_K, LOW);
    digitalWrite(yellowLED_K, HIGH);
  }
}

void greenlight_N() {
  digitalWrite(greenLED_N, HIGH);
  digitalWrite(redLED_N, LOW);
  digitalWrite(yellowLED_N, LOW);
}

void greenlight_P() {
  digitalWrite(greenLED_P, HIGH);
  digitalWrite(redLED_P, LOW);
  digitalWrite(yellowLED_P, LOW);
}

void greenlight_K() {
  digitalWrite(greenLED_K, HIGH);
  digitalWrite(redLED_K, LOW);
  digitalWrite(yellowLED_K, LOW);
}

// =========================================================
// FERTILIZER LOOKUP TABLES
// =========================================================
float getN_PercentagePerHectare(int actual) {
  float ifert_per_hectare = 0;

  // LOW
  if (actual <= 2 && actual >= 0) {
    if      (userInputPlant == 1) ifert_per_hectare = 160; // KANGKONG
    else if (userInputPlant == 2) ifert_per_hectare =  90; // TTMAST
    else if (userInputPlant == 3) ifert_per_hectare =  90; // SSQAHSH
    else if (userInputPlant == 4) ifert_per_hectare =  90; // Eggplant
    else if (userInputPlant == 5) ifert_per_hectare =  90; // Bell Pepper
    else if (userInputPlant == 6) ifert_per_hectare =  90; // Okra
  }
  // MED
  else if (actual <= 3.5 && actual >= 2.1) {
    if      (userInputPlant == 1) ifert_per_hectare = 140;
    else if (userInputPlant == 2) ifert_per_hectare =  80;
    else if (userInputPlant == 3) ifert_per_hectare =  50;
    else if (userInputPlant == 4) ifert_per_hectare =  80;
    else if (userInputPlant == 5) ifert_per_hectare =  80;
    else if (userInputPlant == 6) ifert_per_hectare =  80;
  }
  // HIGH
  else if (actual <= 4.5 && actual >= 3.5) {
    if      (userInputPlant == 1) ifert_per_hectare = 120;
    else if (userInputPlant == 2) ifert_per_hectare =  70;
    else if (userInputPlant == 3) ifert_per_hectare =  40;
    else if (userInputPlant == 4) ifert_per_hectare =  70;
    else if (userInputPlant == 5) ifert_per_hectare =  70;
    else if (userInputPlant == 6) ifert_per_hectare =  80;
  }
  // VERY HIGH
  else if (actual >= 4.5) {
    if      (userInputPlant == 1) ifert_per_hectare = 100;
    else if (userInputPlant == 2) ifert_per_hectare =  60;
    else if (userInputPlant == 3) ifert_per_hectare =  30;
    else if (userInputPlant == 4) ifert_per_hectare =  60;
    else if (userInputPlant == 5) ifert_per_hectare =  60;
    else if (userInputPlant == 6) ifert_per_hectare =  60;
  }

  return ifert_per_hectare;
}

float getP_PPM_Per_Hectare(int actual) {
  float ifert_per_hectare = 0;

  // LOW
  if (actual <= 6 && actual >= 0) {
    if      (userInputPlant == 1) ifert_per_hectare =  60;
    else if (userInputPlant == 2) ifert_per_hectare = 120;
    else if (userInputPlant == 3) ifert_per_hectare =  80;
    else if (userInputPlant == 4) ifert_per_hectare =  80;
    else if (userInputPlant == 5) ifert_per_hectare =  80;
    else if (userInputPlant == 6) ifert_per_hectare =  80;
  }
  // MED
  else if (actual <= 10 && actual >= 7) {
    if      (userInputPlant == 1) ifert_per_hectare = 40;
    else if (userInputPlant == 2) ifert_per_hectare = 90;
    else if (userInputPlant == 3) ifert_per_hectare = 60;
    else if (userInputPlant == 4) ifert_per_hectare = 60;
    else if (userInputPlant == 5) ifert_per_hectare = 60;
    else if (userInputPlant == 6) ifert_per_hectare = 60;
  }
  // MOD HIGH
  else if (actual <= 15 && actual >= 11) {
    if      (userInputPlant == 1) ifert_per_hectare = 30;
    else if (userInputPlant == 2) ifert_per_hectare = 60;
    else if (userInputPlant == 3) ifert_per_hectare = 40;
    else if (userInputPlant == 4) ifert_per_hectare = 40;
    else if (userInputPlant == 5) ifert_per_hectare = 40;
    else if (userInputPlant == 6) ifert_per_hectare = 40;
  }
  // HIGH
  else if (actual <= 20 && actual >= 16) {
    if      (userInputPlant == 1) ifert_per_hectare = 20;
    else if (userInputPlant == 2) ifert_per_hectare = 30;
    else if (userInputPlant == 3) ifert_per_hectare = 30;
    else if (userInputPlant == 4) ifert_per_hectare = 20;
    else if (userInputPlant == 5) ifert_per_hectare = 20;
    else if (userInputPlant == 6) ifert_per_hectare = 20;
  }
  // VERY HIGH
  else if (actual >= 20) {
    ifert_per_hectare = 0;
  }

  return ifert_per_hectare;
}

float getK_PPM_Per_Hectare(int actual) {
  float ifert_per_hectare = 0;

  // LOW
  if (actual <= 75 && actual >= 0) {
    if      (userInputPlant == 1) ifert_per_hectare =  75;
    else if (userInputPlant == 2) ifert_per_hectare =  90;
    else if (userInputPlant == 3) ifert_per_hectare =  60;
    else if (userInputPlant == 4) ifert_per_hectare =  90;
    else if (userInputPlant == 5) ifert_per_hectare = 150;
    else if (userInputPlant == 6) ifert_per_hectare =  90;
  }
  // MED
  else if (actual <= 113 && actual >= 76) {
    if      (userInputPlant == 1) ifert_per_hectare = 60;
    else if (userInputPlant == 2) ifert_per_hectare = 60;
    else if (userInputPlant == 3) ifert_per_hectare = 45;
    else if (userInputPlant == 4) ifert_per_hectare = 60;
    else if (userInputPlant == 5) ifert_per_hectare = 75;
    else if (userInputPlant == 6) ifert_per_hectare = 60;
  }
  // MOD HIGH
  else if (actual <= 150 && actual >= 114) {
    ifert_per_hectare = 30;
  }
  // VERY HIGH
  else if (actual >= 150) {
    ifert_per_hectare = 0;
  }

  return ifert_per_hectare;
}

// =========================================================
// WATER + MIXING
// =========================================================
int openSolenoidValve_Water(int waterDelay) {
  digitalWrite(SolWt, LOW);
  Serial.print("Opening Water for (ms): ");
  Serial.println(waterDelay);

  delay(waterDelay);

  digitalWrite(SolWt, HIGH);
  return 0;
}

void openSolenoidValve_FertilizeChamber() {
  int soilMoisture = analogRead(sensorPin);

  if (soilMoisture <= 500) {
    isMoisture = 0;
  } else if (isMoisture == 1) {
    digitalWrite(SolMx, LOW);

    for (int i = 1; i <= 3600; i++) {
      delay(1000);

      soilMoisture = analogRead(sensorPin);
      Serial.println("Current Moisture Level: " + String(soilMoisture));

      if (soilMoisture <= 500) {
        isMoisture = 0;

        lcd.clear();
        lcd.print("Finished Releasing!");

        Serial.print("Closing, moisture: ");
        Serial.println(soilMoisture);

        digitalWrite(SolMx, HIGH);
        break;
      }
    }
  }
}

// =========================================================
// TIME CALC
// =========================================================
int calculateTime(float remainingvolume_ml) {
  float time_s  = remainingvolume_ml / FLOW_RATE;
  float time_ms = time_s * 1000;

  Serial.println("Time in seconds:");
  Serial.println(time_s);
  Serial.println("Time in ms:");
  Serial.println(time_ms);

  return (int)round(time_ms);
}

// =========================================================
// MODBUS SENSOR READS
// =========================================================
byte nitrogen() {
  digitalWrite(DE, HIGH);
  digitalWrite(RE, HIGH);
  delay(10);

  if (mod.write(nitro, sizeof(nitro)) == 8) {
    digitalWrite(DE, LOW);
    digitalWrite(RE, LOW);

    for (byte i = 0; i < 7; i++) {
      values[i] = mod.read();
      Serial.print(values[i], HEX);
    }
    Serial.println();
  }
  return values[4];
}

byte phosphorous() {
  digitalWrite(DE, HIGH);
  digitalWrite(RE, HIGH);
  delay(10);

  if (mod.write(phos, sizeof(phos)) == 8) {
    digitalWrite(DE, LOW);
    digitalWrite(RE, LOW);

    for (byte i = 0; i < 7; i++) {
      values[i] = mod.read();
      Serial.print(values[i], HEX);
    }
    Serial.println();
  }
  return values[4];
}

byte potassium() {
  digitalWrite(DE, HIGH);
  digitalWrite(RE, HIGH);
  delay(10);

  if (mod.write(pota, sizeof(pota)) == 8) {
    digitalWrite(DE, LOW);
    digitalWrite(RE, LOW);

    for (byte i = 0; i < 7; i++) {
      values[i] = mod.read();
      Serial.print(values[i], HEX);
    }
    Serial.println();
  }
  return values[4];
}

// Created for the purpose of the AFS prototype by Enriquez, Balmeo, Laurito (CCNSHS)
