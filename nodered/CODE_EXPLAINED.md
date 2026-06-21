# Giai thich code ESP32-C3 MQTT + Node-RED

File chinh cua firmware la `main.cpp`. Project nay dung Arduino framework tren ESP32-C3, publish/subscribe MQTT, va dieu khien LED RGB WS2812 built-in tren GPIO10.

## 1. Y tuong tong quat

Co 3 thanh phan:

```text
ESP32-C3  <---- MQTT ---->  broker.emqx.io  <---- MQTT ---->  Node-RED
```

ESP32-C3 va Node-RED khong noi truc tiep voi nhau. Ca hai cung ket noi vao MQTT broker.

ESP32-C3 lam 2 viec:

- Publish du lieu len topic telemetry moi 2 giay.
- Subscribe topic dieu khien LED de nhan lenh tu Node-RED.

Node-RED lam 2 viec:

- Subscribe telemetry/status/LED state de xem du lieu.
- Publish lenh `ON`, `OFF`, `TOGGLE` xuong ESP32-C3.

## 2. Thu vien include

```cpp
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
```

Y nghia:

- `Arduino.h`: cho phep dung `setup()`, `loop()`, `Serial`, `delay()`, `millis()`, kieu `byte`, v.v.
- `WiFi.h`: ket noi ESP32-C3 vao WiFi.
- `PubSubClient.h`: thu vien MQTT client nhe, de publish/subscribe MQTT.
- `Adafruit_NeoPixel.h`: dieu khien LED WS2812/NeoPixel.

## 3. Cau hinh WiFi

```cpp
const char *WIFI_SSID = "...";
const char *WIFI_PASSWORD = "...";
```

Day la ten WiFi va mat khau WiFi. ESP32-C3 thuong chi ket noi WiFi 2.4 GHz, khong phai 5 GHz.

Luu y: khong dua file co mat khau WiFi len GitHub/public.

## 4. Cau hinh MQTT broker

```cpp
const char *MQTT_HOST = "broker.emqx.io";
const uint16_t MQTT_PORT = 1883;
```

- `MQTT_HOST`: dia chi broker MQTT.
- `MQTT_PORT`: cong MQTT thuong, khong TLS, mac dinh la `1883`.

Ban dang dung public broker `broker.emqx.io` de hoc nhanh. Neu dung Mosquitto local, doi `MQTT_HOST` thanh IP may tinh chay Mosquitto, vi du:

```cpp
const char *MQTT_HOST = "192.168.1.5";
```

Khi doi broker trong code, Node-RED cung phai dung cung broker.

## 5. Device ID va topic goc

```cpp
const char *DEVICE_ID = "esp32c3-lab-001";
const char *TOPIC_ROOT = "learn/esp32c3";
```

Code dung 2 gia tri nay de tao topic MQTT.

Trong `setup()` co doan:

```cpp
baseTopic = String(TOPIC_ROOT) + "/" + DEVICE_ID;
telemetryTopic = baseTopic + "/telemetry";
statusTopic = baseTopic + "/status";
ledSetTopic = baseTopic + "/led/set";
ledStateTopic = baseTopic + "/led/state";
```

Neu giu mac dinh, topic se la:

```text
learn/esp32c3/esp32c3-lab-001/telemetry
learn/esp32c3/esp32c3-lab-001/status
learn/esp32c3/esp32c3-lab-001/led/set
learn/esp32c3/esp32c3-lab-001/led/state
```

Y nghia tung topic:

| Topic | Chieu | Noi dung |
| --- | --- | --- |
| `.../telemetry` | ESP32-C3 -> Node-RED | JSON gom counter, uptime, RSSI, trang thai LED |
| `.../status` | ESP32-C3 -> Node-RED | `online` hoac `offline` |
| `.../led/set` | Node-RED -> ESP32-C3 | `ON`, `OFF`, `TOGGLE` |
| `.../led/state` | ESP32-C3 -> Node-RED | `ON` hoac `OFF` |

## 6. Cau hinh LED WS2812

```cpp
constexpr uint8_t RGB_LED_PIN = 10;
constexpr uint8_t RGB_LED_COUNT = 1;
constexpr uint8_t RGB_LED_BRIGHTNESS = 32;
```

- `RGB_LED_PIN = 10`: LED WS2812 built-in nam tren GPIO10.
- `RGB_LED_COUNT = 1`: board co 1 LED RGB.
- `RGB_LED_BRIGHTNESS = 32`: do sang tu 0 den 255. De 32 cho vua mat va tiet kiem dien.

Tao doi tuong LED:

```cpp
Adafruit_NeoPixel rgbLed(RGB_LED_COUNT, RGB_LED_PIN, NEO_RGB + NEO_KHZ800);
```

Y nghia:

- `RGB_LED_COUNT`: so LED.
- `RGB_LED_PIN`: chan data.
- `NEO_RGB`: thu tu mau cua LED. Neu set xanh ma ra mau khac, thu doi thanh `NEO_GRB`.
- `NEO_KHZ800`: tan so giao tiep WS2812 pho bien.

WS2812 khac LED thuong: khong the bat/tat bang `digitalWrite()`. Phai gui du lieu mau bang timing rieng, thu vien NeoPixel lo phan do.

## 7. Cac doi tuong ket noi

```cpp
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
Adafruit_NeoPixel rgbLed(...);
```

Giai thich:

- `WiFiClient`: lop TCP client cua ESP32. MQTT chay tren TCP.
- `PubSubClient mqtt(wifiClient)`: MQTT client dung ket noi TCP o tren.
- `rgbLed`: doi tuong dieu khien LED WS2812.

Noi ngan gon:

```text
WiFiClient = duong day TCP
PubSubClient = giao thuc MQTT tren duong day TCP
Adafruit_NeoPixel = driver LED RGB
```

## 8. Bien trang thai

```cpp
String baseTopic;
String telemetryTopic;
String statusTopic;
String ledSetTopic;
String ledStateTopic;

bool ledOn = false;
unsigned long lastTelemetryMs = 0;
unsigned long lastStateMs = 0;
unsigned long counter = 0;
```

Y nghia:

- Cac bien `String ...Topic`: luu topic MQTT da tao tu `TOPIC_ROOT` va `DEVICE_ID`.
- `ledOn`: trang thai LED hien tai, `true` la bat, `false` la tat.
- `lastTelemetryMs`: moc thoi gian lan publish telemetry gan nhat.
- `lastStateMs`: moc thoi gian lan publish lai status va LED state gan nhat.
- `counter`: so lan da gui telemetry.

`unsigned long` duoc dung vi `millis()` tra ve kieu nay.

## 9. Ham `writeLed(bool on)`

```cpp
void writeLed(bool on) {
  ledOn = on;

  if (ledOn) {
    rgbLed.setPixelColor(0, rgbLed.Color(0, 255, 0));
  } else {
    rgbLed.clear();
  }

  rgbLed.show();

  if (mqtt.connected()) {
    mqtt.publish(ledStateTopic.c_str(), ledOn ? "ON" : "OFF", true);
  }
}
```

Ham nay gom 3 viec:

1. Cap nhat bien trang thai:

```cpp
ledOn = on;
```

2. Doi mau LED:

```cpp
rgbLed.setPixelColor(0, rgbLed.Color(0, 255, 0));
```

- `0`: LED dau tien. Vi chi co 1 LED nen index la 0.
- `rgbLed.Color(0, 255, 0)`: mau xanh la theo RGB.

Neu tat:

```cpp
rgbLed.clear();
```

`clear()` dat tat ca LED ve mau den/tat.

3. Gui du lieu that ra LED:

```cpp
rgbLed.show();
```

Voi NeoPixel, `setPixelColor()` moi chi sua buffer trong RAM. Phai goi `show()` thi LED moi doi mau that.

4. Publish trang thai LED len MQTT:

```cpp
mqtt.publish(ledStateTopic.c_str(), ledOn ? "ON" : "OFF", true);
```

Tham so `true` o cuoi la retained message. Nghia la broker se nho gia tri moi nhat. Node-RED ket noi sau van nhan duoc trang thai LED hien tai.

`c_str()` chuyen `String` cua Arduino thanh chuoi C-style `const char *`, vi thu vien `PubSubClient` can kieu do.

## 10. Ham `printTopics()`

Ham nay chi in cac topic ra Serial Monitor:

```cpp
Serial.println(telemetryTopic);
Serial.println(statusTopic);
Serial.println(ledSetTopic);
Serial.println(ledStateTopic);
```

No giup ban copy/kiem tra topic khi debug voi Node-RED.

## 11. Ham `mqttCallback(...)`

```cpp
void mqttCallback(char *topic, byte *payload, unsigned int length)
```

Day la ham tu dong duoc goi moi khi ESP32-C3 nhan du lieu tu topic da subscribe.

Trong project nay, ESP32-C3 subscribe topic:

```text
learn/esp32c3/esp32c3-lab-001/led/set
```

### 11.1. Chuyen payload thanh `String`

MQTT payload nhan vao la mang byte:

```cpp
byte *payload
unsigned int length
```

No khong phai san la chuoi. Vi vay code tao `String message`, roi noi tung byte vao:

```cpp
String message;
message.reserve(length);

for (unsigned int i = 0; i < length; i++) {
  message += static_cast<char>(payload[i]);
}
```

`message.reserve(length)` giup cap phat bo nho truoc, tranh cap phat lai nhieu lan khi noi chuoi.

### 11.2. Lam sach lenh

```cpp
message.trim();
message.toUpperCase();
```

- `trim()`: bo khoang trang dau/cuoi. Vi du `" ON\n"` thanh `"ON"`.
- `toUpperCase()`: chuyen thanh chu hoa. Vi du `"on"` thanh `"ON"`.

Nho vay Node-RED gui `on`, `ON`, hay ` On ` deu xu ly duoc.

### 11.3. Chi xu ly dung topic LED

```cpp
if (String(topic) != ledSetTopic) {
  return;
}
```

Neu sau nay ESP32-C3 subscribe nhieu topic, doan nay giup ham callback khong xu ly nham.

### 11.4. Xu ly lenh

```cpp
if (message == "ON") {
  writeLed(true);
} else if (message == "OFF") {
  writeLed(false);
} else if (message == "TOGGLE") {
  writeLed(!ledOn);
} else {
  Serial.println("Lenh hop le: ON, OFF, TOGGLE");
}
```

- `ON`: bat LED.
- `OFF`: tat LED.
- `TOGGLE`: dao trang thai hien tai.
- Lenh khac: in huong dan ra Serial Monitor.

`!ledOn` nghia la phu dinh:

```text
neu ledOn dang true  -> !ledOn la false
neu ledOn dang false -> !ledOn la true
```

## 12. Ham `connectWiFi()`

```cpp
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
```

Giai thich:

- `WiFi.mode(WIFI_STA)`: ESP32-C3 dong vai tro station, tuc la ket noi vao router WiFi.
- `WiFi.begin(...)`: bat dau ket noi WiFi.
- `while (WiFi.status() != WL_CONNECTED)`: lap den khi ket noi thanh cong.
- `delay(500)`: moi 0.5 giay in mot dau cham.
- `WiFi.localIP()`: IP ma router cap cho ESP32-C3.

Day la cach viet blocking: neu WiFi chua vao duoc, code se dung o ham nay. Cach nay de hoc de hieu. Khi lam san pham that, ta thuong them timeout hoac reconnect khong chan chuong trinh.

## 13. Ham `connectMQTT()`

Ham nay ket noi ESP32-C3 vao MQTT broker.

```cpp
while (!mqtt.connected()) {
  ...
}
```

No se thu lai den khi MQTT ket noi thanh cong.

### 13.1. Tao client ID

```cpp
String clientId = String("esp32c3-") + DEVICE_ID + "-" +
                  String((uint32_t)ESP.getEfuseMac(), HEX);
```

MQTT moi client can mot client ID. Neu 2 thiet bi dung trung client ID, broker co the da thiet bi cu ra.

Doan nay tao ID gom:

```text
esp32c3- + DEVICE_ID + mot phan MAC address cua chip
```

Nho vay kha nang trung client ID thap hon.

### 13.2. Ket noi co last will

```cpp
mqtt.connect(clientId.c_str(), statusTopic.c_str(), 0, true, "offline")
```

Day la ban `connect()` co Last Will and Testament.

Y nghia cac tham so quan trong:

- `clientId.c_str()`: ten client MQTT.
- `statusTopic.c_str()`: topic broker se publish will message neu ESP32-C3 mat ket noi bat thuong.
- `0`: QoS 0.
- `true`: retained message.
- `"offline"`: noi dung broker se publish neu ESP32-C3 rot ket noi dot ngot.

Noi don gian: neu ESP32-C3 mat dien/mat WiFi, broker se bao `offline` tren topic status.

### 13.3. Sau khi ket noi thanh cong

```cpp
mqtt.publish(statusTopic.c_str(), "online", true);
mqtt.subscribe(ledSetTopic.c_str());
writeLed(ledOn);
```

Y nghia:

- Publish `online` len status topic.
- Subscribe topic nhan lenh LED.
- Publish lai trang thai LED hien tai thong qua `writeLed(ledOn)`.

Vi status va LED state deu retained, Node-RED mo len sau van thay trang thai moi nhat.

Trong ban hien tai, code con publish lai `online` va LED state dinh ky moi 5 giay. Muc dich la de khi hoc voi Node-RED Debug, ban de nhin thay message hon, khong can canh dung luc ESP32-C3 vua reconnect.

## 14. Ham `publishTelemetry()`

```cpp
void publishTelemetry() {
  counter++;

  char payload[192];
  snprintf(payload, sizeof(payload),
           "{\"device\":\"%s\",\"counter\":%lu,\"uptime_ms\":%lu,\"rssi_dbm\":%"
           "ld,\"led\":%s}",
           DEVICE_ID, counter, millis(), WiFi.RSSI(), ledOn ? "true" : "false");

  mqtt.publish(telemetryTopic.c_str(), payload);
  ...
}
```

Ham nay tao JSON va publish len MQTT.

Vi du payload:

```json
{
  "device": "esp32c3-lab-001",
  "counter": 12,
  "uptime_ms": 24000,
  "rssi_dbm": -47,
  "led": true
}
```

Y nghia field:

- `device`: ten thiet bi.
- `counter`: so lan da gui telemetry.
- `uptime_ms`: so millisecond tu khi board boot.
- `rssi_dbm`: cuong do song WiFi, cang gan 0 cang manh. Vi du `-40` tot hon `-80`.
- `led`: trang thai LED dang bat/tat.

`snprintf()` duoc dung thay vi noi `String` de tao payload gon va co gioi han kich thuoc buffer.

```cpp
char payload[192];
```

Neu sau nay them nhieu field JSON hon, tang kich thuoc buffer nay va co the tang:

```cpp
mqtt.setBufferSize(256);
```

Luu y ve chuoi format:

```cpp
"...\"rssi_dbm\":%"
"ld,..."
```

Hai chuoi dat lien nhau nhu tren duoc C++ ghep lai luc bien dich. Ket qua tuong duong:

```cpp
"...\"rssi_dbm\":%ld,..."
```

## 15. Ham `setup()`

`setup()` chay dung 1 lan khi ESP32-C3 boot/reset.

```cpp
Serial.begin(115200);
delay(300);
```

Bat Serial Monitor toc do 115200 baud.

```cpp
rgbLed.begin();
rgbLed.setBrightness(RGB_LED_BRIGHTNESS);
writeLed(false);
```

Khoi dong LED WS2812, dat do sang, va tat LED luc boot.

```cpp
baseTopic = String(TOPIC_ROOT) + "/" + DEVICE_ID;
...
```

Tao cac topic MQTT.

```cpp
printTopics();
connectWiFi();
```

In topic ra Serial, sau do ket noi WiFi.

```cpp
mqtt.setServer(MQTT_HOST, MQTT_PORT);
mqtt.setCallback(mqttCallback);
mqtt.setBufferSize(256);
```

Thiet lap MQTT:

- Broker nao, cong nao.
- Ham callback nao se xu ly message nhan vao.
- Buffer MQTT toi da 256 byte.

Tai sao `connectMQTT()` khong nam trong `setup()`? Vi `loop()` da co logic tu ket noi lai neu MQTT mat ket noi. Lan dau vao `loop()`, neu chua connected thi no se goi `connectMQTT()`.

## 16. Ham `loop()`

`loop()` chay lap di lap lai mai.

```cpp
if (WiFi.status() != WL_CONNECTED) {
  connectWiFi();
}
```

Neu mat WiFi thi ket noi lai.

```cpp
if (!mqtt.connected()) {
  connectMQTT();
}
```

Neu mat MQTT thi ket noi lai.

```cpp
mqtt.loop();
```

Rat quan trong. Ham nay cho `PubSubClient` xu ly:

- Goi callback khi co message moi.
- Duy tri ket noi MQTT.
- Xu ly ping/keepalive.

Neu quen `mqtt.loop()`, ESP32-C3 co the khong nhan lenh tu Node-RED.

```cpp
if (millis() - lastTelemetryMs >= 2000) {
  lastTelemetryMs = millis();
  publishTelemetry();
}
```

Moi 2000 ms, tuc 2 giay, publish telemetry mot lan.

Cach nay tot hon `delay(2000)` trong `loop()`, vi code van con thoi gian de xu ly MQTT lien tuc.

Tuong tu, code publish lai `status` va `led/state` moi 5 giay:

```cpp
if (millis() - lastStateMs >= STATE_INTERVAL_MS) {
  lastStateMs = millis();
  publishStatus();
  publishLedState();
}
```

Day la phan them vao de Node-RED Debug de quan sat hon. Ve ban chat, `status` va `led/state` van la topic trang thai; khi lam san pham that co the chi publish khi reconnect hoac khi LED doi trang thai.

## 17. Luong chay khi board khoi dong

```text
1. Boot ESP32-C3
2. setup()
3. Bat Serial
4. Khoi dong WS2812 va tat LED
5. Tao cac MQTT topic
6. In topic ra Serial Monitor
7. Ket noi WiFi
8. Vao loop()
9. Neu MQTT chua ket noi -> connectMQTT()
10. Publish status = online
11. Subscribe topic led/set
12. Lap mai:
    - mqtt.loop() de nhan lenh
    - moi 2 giay publish telemetry
```

Khi ban bam `LED ON` trong Node-RED:

```text
Node-RED publish "ON"
-> broker.emqx.io
-> ESP32-C3 nhan qua mqttCallback()
-> message thanh "ON"
-> writeLed(true)
-> WS2812 sang xanh
-> ESP32-C3 publish led/state = "ON"
-> Node-RED debug hien "ON"
```

## 18. Mapping voi Node-RED

Trong flow Node-RED:

- `mqtt in` topic `.../telemetry`: nhan JSON telemetry.
- `debug raw telemetry`: hien object JSON.
- `function format telemetry`: bien JSON thanh chuoi de doc.
- `mqtt in` topic `.../status`: nhan `online/offline`.
- `mqtt in` topic `.../led/state`: nhan trang thai LED.
- `inject LED ON/OFF/TOGGLE`: tao payload lenh.
- `mqtt out publish LED command`: gui payload len topic `.../led/set`.

Neu Node-RED khong thay du lieu, kiem tra 3 diem:

- Broker trong Node-RED co phai `broker.emqx.io:1883` khong.
- Topic trong Node-RED co giong topic ESP32-C3 in ra Serial khong.
- ESP32-C3 da vao WiFi va MQTT thanh cong chua.

## 19. Cac cho hay sua khi hoc

### Doi mau LED khi `ON`

Trong `writeLed()`:

```cpp
rgbLed.setPixelColor(0, rgbLed.Color(0, 255, 0));
```

Doi thanh:

```cpp
rgbLed.Color(255, 0, 0) // do
rgbLed.Color(0, 255, 0) // xanh la
rgbLed.Color(0, 0, 255) // xanh duong
rgbLed.Color(255, 255, 255) // trang
```

### Doi do sang LED

```cpp
constexpr uint8_t RGB_LED_BRIGHTNESS = 32;
```

Tang len neu muon sang hon, giam xuong neu qua choi.

### Doi chu ky gui telemetry

Trong `loop()`:

```cpp
if (millis() - lastTelemetryMs >= 2000)
```

`2000` la 2 giay. Doi thanh `1000` de gui moi 1 giay, `5000` de gui moi 5 giay.

### Doi ten thiet bi

```cpp
const char *DEVICE_ID = "esp32c3-lab-001";
```

Neu doi dong nay, topic cung doi theo. Ban phai sua topic trong Node-RED cho khop.

### Dung MQTT broker local

Trong code:

```cpp
const char *MQTT_HOST = "192.168.1.5";
```

Trong Node-RED, mo config MQTT broker va doi server thanh cung IP do.

## 20. Nhung khai niem can nho

- **Publish**: gui message len mot topic.
- **Subscribe**: dang ky nghe message tu mot topic.
- **Topic**: duong dan ten kenh MQTT, vi du `learn/esp32c3/.../telemetry`.
- **Payload**: noi dung message, co the la text, JSON, binary.
- **Retained message**: broker giu lai message moi nhat cua topic.
- **Last Will**: message broker tu publish neu client mat ket noi bat thuong.
- **QoS 0**: gui mot lan, khong dam bao 100%, nhung don gian va nhanh.
- **RSSI**: do manh song WiFi, don vi dBm.

## 21. Bai tap nho de tu hoc

1. Doi mau LED `ON` thanh xanh duong.
2. Them lenh MQTT `RED`, `GREEN`, `BLUE`.
3. Them field `"ip"` vao telemetry.
4. Doi chu ky telemetry thanh 1 giay.
5. Tao them mot node Inject trong Node-RED gui payload `BLUE`.

Neu lam bai 2, ban se sua trong `mqttCallback()` va them ham/logic dat mau LED.
