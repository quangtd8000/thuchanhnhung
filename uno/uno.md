#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_SHT31.h>

// Định nghĩa chân đọc Analog 
#define ANALOG_MQ2_PIN   A2  
#define ANALOG_FIRE_PIN  A3  // Chân A1 này tương đương chân số 15 trên Uno
#define PIN_BUZZER       2

// ======= Khối nút bấm bổ sung =======
#define BTN_FAN          13  // Nút bấm bật quạt (Nhấn ghim xuống GND)
#define BTN_PUMP         12  // Nút bấm bật bơm (Đổi từ 15 sang 12 để tránh trùng với cảm biến lửa A1)

// ======= Khối động cơ L298N =======
#define FAN_IN1      8   
#define FAN_IN2      9   
#define PUMP_IN3     5
#define PUMP_IN4     6

// Ngưỡng kích hoạt
#define THRESHOLD_GAS   300 
#define THRESHOLD_FIRE  300   

LiquidCrystal_I2C lcd(0x27, 16, 2); 
Adafruit_SHT31 sht31 = Adafruit_SHT31();

unsigned long previousLcdMillis = 0;
const long lcdRefreshInterval = 3000; 

void setup() {
  Wire.begin(); 
  
  lcd.init();
  lcd.backlight();
  sht31.begin(0x44);

  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(FAN_IN1, OUTPUT);   pinMode(FAN_IN2, OUTPUT);
  pinMode(PUMP_IN3, OUTPUT);  pinMode(PUMP_IN4, OUTPUT);

  // Cấu hình chân nút bấm với trở kéo lên nguồn nội vi (INPUT_PULLUP)
  pinMode(BTN_FAN, INPUT_PULLUP);
  pinMode(BTN_PUMP, INPUT_PULLUP);

  // Tắt thiết bị ban đầu
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(FAN_IN1, LOW);   digitalWrite(FAN_IN2, LOW);
  digitalWrite(PUMP_IN3, LOW);  digitalWrite(PUMP_IN4, LOW);
}

void loop() {
  unsigned long currentMillis = millis();

  // --- TỰ ĐỘNG SỬA LỖI LCD HIỂN THỊ ---
  if (currentMillis - previousLcdMillis >= lcdRefreshInterval) {
    previousLcdMillis = currentMillis;
    lcd.init();       
    lcd.backlight();  
  }

  // Đọc cảm biến I2C
  float temp = sht31.readTemperature();
  float hum = sht31.readHumidity();
  
  // Đọc giá trị cảm biến Analog
  int gasValue = analogRead(ANALOG_MQ2_PIN);
  int fireValue = analogRead(ANALOG_FIRE_PIN);

  // --- ĐỌC TRẠNG THÁI NÚT BẤM (Nhấn nút = LOW, Thả nút = HIGH) ---
  bool isBtnFanPressed  = (digitalRead(BTN_FAN) == LOW);
  bool isBtnPumpPressed = (digitalRead(BTN_PUMP) == LOW);

  // Logic kiểm tra ngưỡng cảm biến
  bool isGasDanger  = (gasValue > THRESHOLD_GAS);
  bool isFireDanger = (fireValue < THRESHOLD_FIRE); 
  
  // Còi báo (Buzzer) chỉ kêu khi thực sự có nguy hiểm từ cảm biến (Nhấn nút test thiết bị không kêu còi)
  bool alarm = (isGasDanger || isFireDanger);

  // ======= Xử lý QUẠT (Có gas nguy hiểm HOẶC nhấn nút 13 thì bật) =======
  if (isGasDanger || isBtnFanPressed) {
    digitalWrite(FAN_IN1, HIGH); 
    digitalWrite(FAN_IN2, LOW);
  } else {
    digitalWrite(FAN_IN1, LOW);  
    digitalWrite(FAN_IN2, LOW);
  }

  // ======= Xử lý BƠM (Có lửa nguy hiểm HOẶC nhấn nút 12 thì bật) =======
  if (isFireDanger || isBtnPumpPressed) {
    digitalWrite(PUMP_IN3, HIGH); 
    digitalWrite(PUMP_IN4, LOW);
  } else {
    digitalWrite(PUMP_IN3, LOW);  
    digitalWrite(PUMP_IN4, LOW);
  }

  // Điều khiển còi báo
  if (alarm) {
    digitalWrite(PIN_BUZZER, HIGH);
  } else {
    digitalWrite(PIN_BUZZER, LOW);
  }

  // --- HIỂN THỊ LCD 4 PHẦN TỐI GIẢN ---
  lcd.setCursor(0, 0);
  if (!isnan(temp)) {
    lcd.print("T:"); lcd.print((int)temp); lcd.print("C   ");
  } else {
    lcd.print("T:ERR  ");
  }

  lcd.setCursor(9, 0);
  if (!isnan(hum)) {
    lcd.print("H:"); lcd.print((int)hum); lcd.print("%   ");
  } else {
    lcd.print("H:ERR  ");
  }

  lcd.setCursor(0, 1);
  lcd.print("G:");
  lcd.print(gasValue);
  lcd.print("    "); 

  lcd.setCursor(9, 1);
  lcd.print("F:");
  lcd.print(fireValue);
  lcd.print("    ");

  delay(400);
}