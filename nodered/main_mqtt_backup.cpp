#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>

// 1) Sua WiFi nha ban o day.
const char *WIFI_SSID = "301";
const char *WIFI_PASSWORD = "301301301";

// 2) Mac dinh dung public MQTT broker de hoc nhanh voi Node-RED.
//    Neu dung Mosquitto trong mang LAN, doi thanh IPv4 cua may tinh, vi du:
//    const char *MQTT_HOST = "192.168.1.5";
const char *MQTT_HOST = "broker.emqx.io";
const uint16_t MQTT_PORT = 1883;

// 3) Neu doi DEVICE_ID, doi topic trong flow Node-RED cho khop.
const char *DEVICE_ID = "esp32c3-lab-001";
const char *TOPIC_ROOT = "learn/esp32c3";

// Board cua ban dung LED RGB WS2812 built-in tren GPIO10.
// WS2812 khong dieu khien bang digitalWrite nhu LED thuong.
constexpr uint8_t RGB_LED_PIN = 10;
constexpr uint8_t RGB_LED_COUNT = 1;
constexpr uint8_t RGB_LED_BRIGHTNESS = 32;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
Adafruit_NeoPixel rgbLed(RGB_LED_COUNT, RGB_LED_PIN, NEO_RGB + NEO_KHZ800);

String baseTopic;
String telemetryTopic;
String statusTopic;
String ledSetTopic;
String ledStateTopic;

constexpr unsigned long TELEMETRY_INTERVAL_MS = 2000;
constexpr unsigned long STATE_INTERVAL_MS = 5000;

bool ledOn = false;
unsigned long lastTelemetryMs = 0;
unsigned long lastStateMs = 0;
unsigned long counter = 0;

void publishText(const String &topic, const char *payload, bool retained) {
  if (!mqtt.connected()) {
    return;
  }

  mqtt.publish(topic.c_str(), payload, retained);

  Serial.print("MQTT out [");
  Serial.print(topic);
  Serial.print("] ");
  Serial.println(payload);
}

void publishStatus() {
  publishText(statusTopic, "online", true);
}

void publishLedState() {
  publishText(ledStateTopic, ledOn ? "ON" : "OFF", true);
}

void writeLed(bool on) {
  ledOn = on;

  if (ledOn) {
    rgbLed.setPixelColor(0, rgbLed.Color(0, 255, 0));
  } else {
    rgbLed.clear();
  }

  rgbLed.show();

  publishLedState();
}

void printTopics() {
  Serial.println();
  Serial.println("MQTT topics:");
  Serial.print("  Telemetry : ");
  Serial.println(telemetryTopic);
  Serial.print("  Status    : ");
  Serial.println(statusTopic);
  Serial.print("  LED set   : ");
  Serial.println(ledSetTopic);
  Serial.print("  LED state : ");
  Serial.println(ledStateTopic);
  Serial.println();
}

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  String message;
  message.reserve(length);

  for (unsigned int i = 0; i < length; i++) {
    message += static_cast<char>(payload[i]);
  }

  message.trim();
  message.toUpperCase();

  Serial.print("MQTT in  [");
  Serial.print(topic);
  Serial.print("] ");
  Serial.println(message);

  if (String(topic) != ledSetTopic) {
    return;
  }

  if (message == "ON") {
    writeLed(true);
  } else if (message == "OFF") {
    writeLed(false);
  } else if (message == "TOGGLE") {
    writeLed(!ledOn);
  } else {
    Serial.println("Lenh hop le: ON, OFF, TOGGLE");
  }
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Dang ket noi WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("WiFi OK, IP ESP32-C3: ");
  Serial.println(WiFi.localIP());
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

    if (mqtt.connect(clientId.c_str(), statusTopic.c_str(), 0, true,
                     "offline")) {
      Serial.println("OK");
      publishStatus();
      mqtt.subscribe(ledSetTopic.c_str());
      writeLed(ledOn);

      Serial.print("Da subscribe: ");
      Serial.println(ledSetTopic);
    } else {
      Serial.print("loi, state=");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void publishTelemetry() {
  counter++;

  char payload[192];
  snprintf(payload, sizeof(payload),
           "{\"device\":\"%s\",\"counter\":%lu,\"uptime_ms\":%lu,\"rssi_dbm\":%"
           "ld,\"led\":%s}",
           DEVICE_ID, counter, millis(), WiFi.RSSI(), ledOn ? "true" : "false");

  mqtt.publish(telemetryTopic.c_str(), payload);

  Serial.print("MQTT out [");
  Serial.print(telemetryTopic);
  Serial.print("] ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  rgbLed.begin();
  rgbLed.setBrightness(RGB_LED_BRIGHTNESS);
  writeLed(false);

  baseTopic = String(TOPIC_ROOT) + "/" + DEVICE_ID;
  telemetryTopic = baseTopic + "/telemetry";
  statusTopic = baseTopic + "/status";
  ledSetTopic = baseTopic + "/led/set";
  ledStateTopic = baseTopic + "/led/state";

  printTopics();
  connectWiFi();

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(256);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!mqtt.connected()) {
    connectMQTT();
  }

  mqtt.loop();

  if (millis() - lastTelemetryMs >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryMs = millis();
    publishTelemetry();
  }

  if (millis() - lastStateMs >= STATE_INTERVAL_MS) {
    lastStateMs = millis();
    publishStatus();
    publishLedState();
  }
}
