# ESP32-C3 MQTT + Node-RED lab

Project này dùng để học vòng lặp MQTT cơ bản:

- ESP32-C3 kết nối WiFi và MQTT broker.
- ESP32-C3 publish JSON telemetry mỗi 2 giây.
- Node-RED subscribe telemetry/status/LED state.
- Node-RED gửi lệnh `ON`, `OFF`, `TOGGLE` để điều khiển LED RGB WS2812 built-in.

## File đã chuẩn bị

- `main.cpp`: firmware Arduino cho ESP32-C3.
- `platformio.ini`: cấu hình PlatformIO, board mặc định là `esp32-c3-devkitm-1`.
- `flows/esp32-c3-mqtt-node-red.json`: flow Node-RED để import.
- `CODE_EXPLAINED.md`: giải thích chi tiết code theo từng khối.
- `.gitignore`: bỏ qua thư mục build `.pio/`.

## 1. Sửa firmware

Mở `main.cpp` và sửa:

```cpp
const char *WIFI_SSID = "TEN_WIFI";
const char *WIFI_PASSWORD = "MAT_KHAU_WIFI";
```

Mặc định project dùng public broker:

```cpp
const char *MQTT_HOST = "broker.emqx.io";
const uint16_t MQTT_PORT = 1883;
```

Nếu bạn dùng broker local như Mosquitto trên máy tính, đổi `MQTT_HOST` thành IPv4 của máy tính, ví dụ `192.168.1.5`, rồi trong Node-RED cũng đổi MQTT broker sang IP đó.

Topic mặc định:

```text
learn/esp32c3/esp32c3-lab-001/telemetry
learn/esp32c3/esp32c3-lab-001/status
learn/esp32c3/esp32c3-lab-001/led/set
learn/esp32c3/esp32c3-lab-001/led/state
```

Nếu đổi `DEVICE_ID`, nhớ đổi topic trong Node-RED cho khớp.

LED trong firmware đang cấu hình là WS2812 built-in trên GPIO10:

```cpp
constexpr uint8_t RGB_LED_PIN = 10;
```

Lệnh `ON` sẽ bật màu xanh lá, `OFF` sẽ tắt LED, `TOGGLE` sẽ đảo trạng thái.

## 2. Build và nạp ESP32-C3

Chạy trong thư mục project:

```powershell
pio run
pio run -t upload
pio device monitor -b 115200
```

Nếu có nhiều cổng COM:

```powershell
pio device list
pio run -t upload --upload-port COMx
pio device monitor -p COMx -b 115200
```

Trong Serial Monitor bạn sẽ thấy IP WiFi, trạng thái MQTT, các topic và payload JSON được gửi đi.

## 3. Mở Node-RED trên trình duyệt

Chạy:

```powershell
node-red
```

Sau đó mở:

```text
http://127.0.0.1:1880
```

## 4. Import flow Node-RED

Trong trình duyệt Node-RED:

1. Bấm menu góc phải trên cùng.
2. Chọn **Import**.
3. Chọn tab **Clipboard**.
4. Bấm **select a file to import** hoặc dán nội dung file `flows/esp32-c3-mqtt-node-red.json`.
5. Bấm **Import**.
6. Bấm **Deploy**.

Mở tab Debug ở cạnh phải để xem dữ liệu.

## 5. Test trên Node-RED

Sau khi ESP32-C3 đã online:

- Debug `online/offline` sẽ hiện `online`.
- Debug `raw telemetry` sẽ hiện object JSON.
- Debug `readable telemetry` sẽ hiện chuỗi dễ đọc.
- Bấm node inject `LED ON`, `LED OFF`, hoặc `LED TOGGLE` để gửi lệnh xuống ESP32-C3.
- Debug `LED state debug` sẽ hiện trạng thái LED trả về.

Firmware cũng gửi lại `status` và `led/state` mỗi 5 giây để dễ quan sát trong Debug của Node-RED.

## Lưu ý khi học

- MQTT broker là "trạm trung gian". ESP32-C3 và Node-RED không nói trực tiếp với nhau; cả hai cùng kết nối vào broker.
- Public broker là môi trường học nhanh, topic không riêng tư. Không gửi mật khẩu hoặc dữ liệu nhạy cảm.
- ESP32-C3 thường chỉ dùng WiFi 2.4 GHz.
- Nếu LED không đổi trạng thái, kiểm tra lại chân `RGB_LED_PIN` và kiểu màu `NEO_GRB` trong `main.cpp`.
- Nếu Node-RED không thấy dữ liệu, kiểm tra topic giữa firmware và flow có giống nhau từng ký tự không.
