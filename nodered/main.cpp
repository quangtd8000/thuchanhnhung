#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>

// 1) Cấu hình WiFi (Khôi phục từ backup)
const char *WIFI_SSID = "SkyNet";
const char *WIFI_PASSWORD = "12345678123";

// 2) Cấu hình MQTT (Khôi phục từ backup)
const char *MQTT_HOST = "broker.emqx.io";
const uint16_t MQTT_PORT = 1883;

// 3) Cấu hình thiết bị và Topic
const char *DEVICE_ID = "esp32c3-lab-001";
const char *TOPIC_ROOT = "learn/esp32c3";

// Cấu hình LED RGB WS2812 (chân GPIO 10)
constexpr uint8_t RGB_LED_PIN = 10;
constexpr uint8_t RGB_LED_COUNT = 1;
constexpr uint8_t RGB_LED_BRIGHTNESS = 32;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
Adafruit_NeoPixel rgbLed(RGB_LED_COUNT, RGB_LED_PIN, NEO_RGB + NEO_KHZ800);

// Cổng giao tiếp
#define PCSerial Serial
// Dùng UART1 để NHẬN dữ liệu từ Uno (chỉ cần RX)
HardwareSerial UnoSerial(1);

// Trạng thái thiết bị ngoại vi
bool espPumpState = false;
bool espFanState = false;

String baseTopic;
String telemetryTopic;
String statusTopic;
String ledSetTopic;
String ledStateTopic;

// Các topic mới để điều khiển Bơm (Pump) và Quạt (Fan)
String commandTopic;
String altCommandTopic;

bool ledOn = false; // Trạng thái LED điều khiển từ Node-RED (MQTT)
unsigned long lastStatusMs = 0;
constexpr unsigned long STATUS_INTERVAL_MS =
    10000; // Gửi trạng thái online mỗi 10s

// Hàm cập nhật màu sắc LED dựa vào trạng thái ledOn
void updateBaseLed() {
  if (ledOn) {
    rgbLed.setPixelColor(0,
                         rgbLed.Color(0, 255, 0)); // Màu xanh lá (Green) khi ON
  } else {
    rgbLed.clear(); // Tắt LED khi OFF
  }
  rgbLed.show();
}

void blinkBlue() {
  // Nháy màu xanh dương khi nhận được dữ liệu UART từ Uno
  rgbLed.setPixelColor(0, rgbLed.Color(0, 0, 255));
  rgbLed.show();
  delay(100);
  updateBaseLed(); // Trả lại màu nền cũ
}

void publishText(const String &topic, const char *payload, bool retained) {
  if (!mqtt.connected()) {
    return;
  }
  mqtt.publish(topic.c_str(), payload, retained);
}

void publishStatus() { publishText(statusTopic, "online", true); }

void publishLedState() {
  publishText(ledStateTopic, ledOn ? "ON" : "OFF", true);
}

void writeLed(bool on) {
  ledOn = on;
  updateBaseLed();
  publishLedState();
}

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  String message;
  message.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    message += static_cast<char>(payload[i]);
  }
  message.trim();
  message.toUpperCase();

  // 1. Điều khiển LED RGB onboard
  if (String(topic) == ledSetTopic) {
    if (message == "ON") {
      writeLed(true);
    } else if (message == "OFF") {
      writeLed(false);
    } else if (message == "TOGGLE") {
      writeLed(!ledOn);
    }
  }
  // 2. Nhận lệnh từ topic /command -> gửi qua UART xuống Uno
  else if (String(topic) == commandTopic || String(topic) == altCommandTopic) {
    if (message == "FAN_ON") {
      espFanState = true;
      UnoSerial.println("Q_ON");
      delay(10);
      UnoSerial.println("Q_ON");
      Serial.println("-> MQTT: FAN_ON. Sending Q_ON to Uno (x2)");
    } else if (message == "FAN_OFF") {
      espFanState = false;
      UnoSerial.println("Q_OFF");
      delay(10);
      UnoSerial.println("Q_OFF");
      Serial.println("-> MQTT: FAN_OFF. Sending Q_OFF to Uno (x2)");
    } else if (message == "PUMP_ON") {
      espPumpState = true;
      UnoSerial.println("B_ON");
      delay(10);
      UnoSerial.println("B_ON");
      Serial.println("-> MQTT: PUMP_ON. Sending B_ON to Uno (x2)");
    } else if (message == "PUMP_OFF") {
      espPumpState = false;
      UnoSerial.println("B_OFF");
      delay(10);
      UnoSerial.println("B_OFF");
      Serial.println("-> MQTT: PUMP_OFF. Sending B_OFF to Uno (x2)");
    }
  }
}

void scanWiFi() {
  Serial.println("\n--- WiFi Scan Start ---");
  int n = WiFi.scanNetworks();
  Serial.println("WiFi Scan Done!");
  if (n == 0) {
    Serial.println("No networks found.");
  } else {
    Serial.printf("Found %d networks:\n", n);
    for (int i = 0; i < n; ++i) {
      Serial.printf("  %d: SSID: %s | RSSI: %d dBm | Ch: %d | Enc: ", i + 1,
                    WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i));
      switch (WiFi.encryptionType(i)) {
      case WIFI_AUTH_OPEN:
        Serial.print("OPEN");
        break;
      case WIFI_AUTH_WEP:
        Serial.print("WEP");
        break;
      case WIFI_AUTH_WPA_PSK:
        Serial.print("WPA-PSK");
        break;
      case WIFI_AUTH_WPA2_PSK:
        Serial.print("WPA2-PSK");
        break;
      case WIFI_AUTH_WPA_WPA2_PSK:
        Serial.print("WPA+WPA2-PSK");
        break;
      case WIFI_AUTH_WPA2_ENTERPRISE:
        Serial.print("WPA2-Enterprise");
        break;
      default:
        Serial.print("Unknown");
        break;
      }
      Serial.println();
      delay(10);
    }
  }
  Serial.println("-----------------------\n");
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);

  // Quét các mạng WiFi khả dụng để debug
  scanWiFi();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Dang ket noi WiFi: ");
  Serial.println(WIFI_SSID);

  // Nháy LED đỏ khi đang kết nối WiFi
  while (WiFi.status() != WL_CONNECTED) {
    rgbLed.setPixelColor(0, rgbLed.Color(255, 0, 0)); // Màu đỏ
    rgbLed.show();
    delay(250);
    rgbLed.clear();
    rgbLed.show();
    delay(250);
    Serial.print(".");
  }

  Serial.println("\nWiFi OK!");
  Serial.print("IP ESP32-C3: ");
  Serial.println(WiFi.localIP());

  // Sáng màu xanh dương 1 giây báo WiFi OK
  rgbLed.setPixelColor(0, rgbLed.Color(0, 0, 255));
  rgbLed.show();
  delay(1000);
  updateBaseLed();
}

void connectMQTT() {
  while (!mqtt.connected()) {
    String clientId = String("esp32c3-") + DEVICE_ID + "-" +
                      String((uint32_t)ESP.getEfuseMac(), HEX);

    Serial.print("Dang ket noi MQTT ");
    Serial.print(MQTT_HOST);
    Serial.print(":");
    Serial.print(MQTT_PORT);
    Serial.print(" ... ");

    // Nháy vàng khi đang kết nối MQTT
    rgbLed.setPixelColor(0, rgbLed.Color(255, 255, 0)); // Màu vàng
    rgbLed.show();

    if (mqtt.connect(clientId.c_str(), statusTopic.c_str(), 0, true,
                     "offline")) {
      Serial.println("OK");
      publishStatus();

      // Subscribe các topic điều khiển
      mqtt.subscribe(ledSetTopic.c_str());
      mqtt.subscribe(commandTopic.c_str());
      mqtt.subscribe(altCommandTopic.c_str());

      writeLed(ledOn);

      Serial.println("Da subscribe cac topic dieu khien!");
    } else {
      Serial.print("Loi, state=");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

// Hàm gửi dữ liệu telemetry đầy đủ lên Node-RED qua MQTT
void publishSensorData(float temp, float humi, float flame, float gas,
                       const char *pump, const char *fan) {
  char payload[256];
  snprintf(
      payload, sizeof(payload),
      "{\"device\":\"%s\",\"temp\":%.2f,\"humi\":%.2f,\"flame\":%.2f,\"gas\":%."
      "2f,\"pump\":\"%s\",\"fan\":\"%s\",\"rssi_dbm\":%ld,\"uptime_ms\":%lu}",
      DEVICE_ID, temp, humi, flame, gas, pump, fan, WiFi.RSSI(), millis());

  mqtt.publish(telemetryTopic.c_str(), payload);
}

void setup() {
  // Serial: USB CDC kết nối với Laptop
  Serial.begin(115200);
  delay(5000); // Chờ 5 giây để kịp kết nối Monitor

  // UART1: RX (GPIO 4), TX (GPIO 5) để giao tiếp 2 chiều với Uno
  UnoSerial.begin(9600, SERIAL_8N1, 4, 5);

  rgbLed.begin();
  rgbLed.setBrightness(RGB_LED_BRIGHTNESS);
  updateBaseLed();

  baseTopic = String(TOPIC_ROOT) + "/" + DEVICE_ID;
  telemetryTopic = baseTopic + "/telemetry";
  statusTopic = baseTopic + "/status";
  ledSetTopic = baseTopic + "/led/set";
  ledStateTopic = baseTopic + "/led/state";

  // Khởi tạo các topic điều khiển thiết bị ngoại vi
  commandTopic = "learn/esp32c3-lab-001/command";
  altCommandTopic = baseTopic + "/command";

  connectWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(256);
}

String inputBuffer = "";

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!mqtt.connected()) {
    connectMQTT();
  }

  mqtt.loop();

  // Đọc dữ liệu UART gửi từ Uno qua Serial0
  while (UnoSerial.available() > 0) {
    char c = UnoSerial.read();

    if (c == '\n') {
      inputBuffer.trim();

      if (inputBuffer.length() > 0) {
        float temp, humi, flame, gas;
        char pump_status[16] = "off";
        char fan_status[16] = "off";

        // Thử parse 6 trường (định dạng mới)
        int parsed =
            sscanf(inputBuffer.c_str(), "S,%f,%f,%f,%f,%15[^,],%15s", &temp,
                   &humi, &flame, &gas, pump_status, fan_status);
        if (parsed != 6) {
          parsed = sscanf(inputBuffer.c_str(), "s,%f,%f,%f,%f,%15[^,],%15s",
                          &temp, &humi, &flame, &gas, pump_status, fan_status);
        }

        // Nếu không đủ 6 trường, thử parse 4 trường (định dạng cũ)
        if (parsed != 6) {
          parsed = sscanf(inputBuffer.c_str(), "S,%f,%f,%f,%f", &temp, &humi,
                          &flame, &gas);
          if (parsed != 4) {
            parsed = sscanf(inputBuffer.c_str(), "s,%f,%f,%f,%f", &temp, &humi,
                            &flame, &gas);
          }
          if (parsed == 4) {
            parsed = 6; // Đánh dấu là đã parse thành công (sử dụng giá trị off
                        // mặc định cho Bơm và Quạt)
          }
        }

        if (parsed == 6) {
          // Nháy LED RGB màu xanh dương báo nhận được dữ liệu UART hợp lệ
          blinkBlue();

          // Đẩy dữ liệu đầy đủ lên Node-RED qua MQTT
          publishSensorData(temp, humi, flame, gas, pump_status, fan_status);
        }
      }
      inputBuffer = ""; // Reset buffer
    } else if (c != '\r') {
      inputBuffer += c;
    }
  }

  // Gửi trạng thái online định kỳ
  if (millis() - lastStatusMs >= STATUS_INTERVAL_MS) {
    lastStatusMs = millis();
    publishStatus();
  }
}
