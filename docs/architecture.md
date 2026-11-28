# Kiến trúc 5 tầng mở rộng — Đề tài 52

Hệ thống được mở rộng thêm một tầng **Result Application** để thể hiện kết quả cuối của quá trình demo Wokwi.

Điểm quan trọng: app cuối **không tạo dữ liệu demo** và **không tham gia thuật toán đếm**.

## Tầng 1 — Sensing / Device

Thiết bị:

- 2 × HC-SR04
- ESP32
- LCD 16×2 I2C
- LED xanh
- LED đỏ
- Buzzer

Logic:

```text
A → B = IN
B → A = OUT
CURRENT = IN - OUT
```

ESP32 là nơi xác định kết quả đếm.

## Tầng 2 — Network / MQTT Client

ESP32 kết nối Wi-Fi và giao tiếp MQTT.

ESP32 publish:

```text
nhom17/people/status
nhom17/people/event
```

ESP32 subscribe:

```text
nhom17/people/cmd/reset
nhom17/people/cmd/max
```

## Tầng 3 — MQTT Broker

Mosquitto là broker trung gian.

Nhiệm vụ:

- nhận bản tin từ Publisher;
- đọc Topic;
- tìm Subscriber của Topic;
- chuyển Payload đến đúng MQTT Client.

Mosquitto **không đếm người** và **không tính CURRENT**.

## Tầng 4 — Middleware / Node-RED

Node-RED:

- subscribe dữ liệu từ ESP32;
- parse JSON;
- chuẩn hóa trạng thái;
- lưu snapshot kết quả gần nhất;
- lưu lịch sử CURRENT và event;
- cung cấp Result API cho app tầng cuối;
- vẫn giữ Dashboard 2.0 để kiểm tra/điều khiển kỹ thuật.

Result API:

```text
GET http://127.0.0.1:1880/api/people/result
```

Ví dụ:

```json
{
  "in": 5,
  "out": 2,
  "current": 3,
  "max": 3,
  "remaining": 0,
  "status": "MAX",
  "displayStatus": "ĐẠT GIỚI HẠN",
  "online": true
}
```

## Tầng 5 — Result Application

Thư mục:

```text
result-app/
```

App chỉ đọc Result API và hiển thị:

- IN;
- OUT;
- CURRENT;
- MAX;
- số chỗ còn lại;
- trạng thái sức chứa;
- sự kiện gần nhất;
- lịch sử sự kiện;
- biểu đồ CURRENT theo thời gian;
- thời điểm cập nhật;
- trạng thái dữ liệu online/offline.

App **không có**:

- nút Sensor A/B;
- nút giả lập IN/OUT;
- chức năng tự sửa CURRENT;
- RESET;
- SET MAX.

Do đó app là tầng **thể hiện kết quả của đồ án**, không phải app demo quá trình.

## Luồng dữ liệu chính

```text
HC-SR04 A/B
    ↓
Wokwi mô phỏng tín hiệu cảm biến
    ↓
ESP32 State Machine
    ↓ kết quả IN / OUT / CURRENT
Wi-Fi + MQTT
    ↓
Mosquitto Broker
    ↓
Node-RED Middleware
    ↓ HTTP Result API
Result App
    ↓
Người dùng xem kết quả cuối
```

## Chiều điều khiển kỹ thuật

Chiều này vẫn tồn tại ở Node-RED Dashboard, nhưng **không xuất hiện trong Result App**:

```text
Node-RED Dashboard
    ↓ MQTT
Mosquitto
    ↓
ESP32
    ↓
RESET / SET MAX
```

## Ý nghĩa khi báo cáo

Có thể giải thích ngắn:

> Wokwi chỉ mô phỏng cảm biến. ESP32 mới là nơi xử lý State Machine và tạo ra IN, OUT, CURRENT. MQTT đưa kết quả đó qua Mosquitto đến Node-RED. Node-RED làm middleware và cung cấp API. Tầng app cuối chỉ thể hiện kết quả cho người dùng, nên app không can thiệp vào logic đếm.
