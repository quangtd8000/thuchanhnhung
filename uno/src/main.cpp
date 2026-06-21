/**
 * @file main.cpp
 * @brief Arduino Uno - Merged sensors, control logic, LCD, L298N and SoftwareSerial UART
 * 
 * Hardware Assignments:
 * - Gas Sensor (MQ-2): A2
 * - Flame Sensor: A3
 * - SHT31 Temp/Humi Sensor: I2C (SDA=A4, SCL=A5)
 * - LCD 16x2: I2C (Address 0x27)
 * - Buzzer: Pin 2
 * - Button Fan: Pin 13 (INPUT_PULLUP)
 * - Button Pump: Pin 12 (INPUT_PULLUP)
 * - L298N Motor Driver Fan: IN1=Pin 8, IN2=Pin 9
 * - L298N Motor Driver Pump: IN3=Pin 5, IN4=Pin 6
 * - SoftwareSerial to ESP32-C3: RX=Pin 10, TX=Pin 11 (Baud rate 9600)
 */

#include <Arduino.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_SHT31.h>

// --- SoftwareSerial Configuration ---
// RX=Pin 10 (Receive commands from ESP32), TX=Pin 11 (Send telemetry to ESP32)
SoftwareSerial espSerial(10, 11);

// --- Pin Definitions ---
#define ANALOG_MQ2_PIN   A2  
#define ANALOG_FIRE_PIN  A3  
#define PIN_BUZZER       2

#define FAN_IN1          8   
#define FAN_IN2          9   
#define PUMP_IN3         5
#define PUMP_IN4         6

// --- Thresholds ---
#define THRESHOLD_GAS    600 
#define THRESHOLD_FIRE   300   

// --- I2C Devices ---
LiquidCrystal_I2C lcd(0x27, 16, 2); 
Adafruit_SHT31 sht31 = Adafruit_SHT31();

// --- State Variables ---
bool cmdPumpState = false; // Command state from ESP32-C3/Node-RED
bool cmdFanState = false;  // Command state from ESP32-C3/Node-RED
bool pumpState = false;    // Actual output pump state
bool fanState = false;     // Actual output fan state

// Sensor variables (Global to share between reading block and telemetry block)
float tempVal = NAN;
float humiVal = NAN;
int gasVal = 0;
int fireVal = 1023;
bool isGasDanger = false;
bool isFireDanger = false;

// --- Timing Configurations ---
const unsigned long TX_INTERVAL = 2000;         // Telemetry interval (2 seconds)
const unsigned long SENSOR_INTERVAL = 500;       // Sensor read & LCD update interval (500 ms)
const unsigned long LCD_REFRESH_INTERVAL = 3000; // LCD auto-reset interval (3 seconds)

unsigned long lastTxTime = 0;
unsigned long lastSensorTime = 0;
unsigned long previousLcdMillis = 0;

// UART command buffer
String inputBuffer = "";

void setup() {
  // Start Hardware Serial for local debugging
  Serial.begin(9600);
  // Start Software Serial for ESP32-C3 communication
  espSerial.begin(9600);

  // Initialize I2C Bus, LCD, and SHT31
  Wire.begin(); 
  lcd.init();
  lcd.backlight();
  
  if (!sht31.begin(0x44)) {
    Serial.println("Could not find a valid SHT31 sensor, check wiring!");
  }

  // Pin modes
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(FAN_IN1, OUTPUT);
  pinMode(FAN_IN2, OUTPUT);
  pinMode(PUMP_IN3, OUTPUT);
  pinMode(PUMP_IN4, OUTPUT);

  // Initialize all outputs to OFF
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(FAN_IN1, LOW);   digitalWrite(FAN_IN2, LOW);
  digitalWrite(PUMP_IN3, LOW);  digitalWrite(PUMP_IN4, LOW);

  Serial.println("Merged Arduino Uno System ready.");
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. LCD Auto-Reset logic (Fixes standard display glitch issues)
  if (currentMillis - previousLcdMillis >= LCD_REFRESH_INTERVAL) {
    previousLcdMillis = currentMillis;
    lcd.init();       
    lcd.backlight();  
  }

  // 2. Receive commands from ESP32-C3 via SoftwareSerial
  while (espSerial.available() > 0) {
    char c = espSerial.read();
    
    if (c == '\n') {
      inputBuffer.trim();
      
      if (inputBuffer.length() > 0) {
        if (inputBuffer.indexOf("B_ON") >= 0) {
          cmdPumpState = true;
          Serial.println("UART cmd: B_ON -> cmdPumpState=true");
        } else if (inputBuffer.indexOf("B_OFF") >= 0) {
          cmdPumpState = false;
          Serial.println("UART cmd: B_OFF -> cmdPumpState=false");
        } else if (inputBuffer.indexOf("Q_ON") >= 0) {
          cmdFanState = true;
          Serial.println("UART cmd: Q_ON -> cmdFanState=true");
        } else if (inputBuffer.indexOf("Q_OFF") >= 0) {
          cmdFanState = false;
          Serial.println("UART cmd: Q_OFF -> cmdFanState=false");
        }
      }
      inputBuffer = ""; // Reset buffer
    } else if (c != '\r') {
      inputBuffer += c;
    }
  }

  // 3. Read physical sensors and update LCD display (Non-blocking every 500ms)
  if (currentMillis - lastSensorTime >= SENSOR_INTERVAL) {
    lastSensorTime = currentMillis;

    // Read SHT31
    tempVal = sht31.readTemperature();
    humiVal = sht31.readHumidity();
    
    // Read Analog sensors
    gasVal = analogRead(ANALOG_MQ2_PIN);
    fireVal = analogRead(ANALOG_FIRE_PIN);

    // Compute danger states
    isGasDanger  = (gasVal > THRESHOLD_GAS);
    isFireDanger = (fireVal < THRESHOLD_FIRE);

    // Update LCD screen
    lcd.setCursor(0, 0);
    if (!isnan(tempVal)) {
      lcd.print("T:"); lcd.print((int)tempVal); lcd.print("C   ");
    } else {
      lcd.print("T:ERR  ");
    }

    lcd.setCursor(9, 0);
    if (!isnan(humiVal)) {
      lcd.print("H:"); lcd.print((int)humiVal); lcd.print("%   ");
    } else {
      lcd.print("H:ERR  ");
    }

    lcd.setCursor(0, 1);
    lcd.print("G:");
    lcd.print(gasVal);
    lcd.print("    "); 

    lcd.setCursor(9, 1);
    lcd.print("F:");
    lcd.print(fireVal);
    lcd.print("    ");
  }

  // 5. Control outputs using merged Auto + Manual logic
  
  // Fan logic: turns on if gas danger OR UART commanded
  bool fanOn = isGasDanger || cmdFanState;
  if (fanOn) {
    digitalWrite(FAN_IN1, HIGH); 
    digitalWrite(FAN_IN2, LOW);
    fanState = true;
  } else {
    digitalWrite(FAN_IN1, LOW);  
    digitalWrite(FAN_IN2, LOW);
    fanState = false;
  }

  // Pump logic: turns on if fire danger OR UART commanded
  bool pumpOn = isFireDanger || cmdPumpState;
  if (pumpOn) {
    digitalWrite(PUMP_IN3, HIGH); 
    digitalWrite(PUMP_IN4, LOW);
    pumpState = true;
  } else {
    digitalWrite(PUMP_IN3, LOW);  
    digitalWrite(PUMP_IN4, LOW);
    pumpState = false;
  }

  // Buzzer logic: sounds ONLY when actual gas or fire sensor alarm triggers
  bool alarm = isGasDanger || isFireDanger;
  if (alarm) {
    digitalWrite(PIN_BUZZER, HIGH);
  } else {
    digitalWrite(PIN_BUZZER, LOW);
  }

  // 6. Send Telemetry to ESP32-C3 via SoftwareSerial (Pin 11)
  if (currentMillis - lastTxTime >= TX_INTERVAL) {
    lastTxTime = currentMillis;

    espSerial.print("S,");
    if (!isnan(tempVal)) espSerial.print(tempVal, 2); else espSerial.print(0.0);
    espSerial.print(",");
    if (!isnan(humiVal)) espSerial.print(humiVal, 2); else espSerial.print(0.0);
    espSerial.print(",");
    espSerial.print(fireVal);
    espSerial.print(",");
    espSerial.print(gasVal);
    espSerial.print(",");
    espSerial.print(pumpState ? "on" : "off");
    espSerial.print(",");
    espSerial.println(fanState ? "on" : "off"); // Ends with \r\n
  }
}
