# Result App — tầng hiển thị kết quả cuối

Đây là **tầng app bổ sung** cho Đề tài 52.

Mục tiêu của app là **thể hiện kết quả do Wokwi/ESP32 tạo ra**, không dùng app để mô phỏng quá trình.

## App KHÔNG làm gì?

- Không có nút giả lập Sensor A/B.
- Không có nút giả lập khách vào/ra.
- Không tự tăng IN/OUT/CURRENT.
- Không gửi RESET hoặc SET MAX.
- Không thay thế firmware ESP32.
- Không thay thế MQTT.

Mọi số liệu trên app phải xuất phát từ chuỗi thật:

```text
Wokwi
  ↓
ESP32 State Machine
  ↓
MQTT
  ↓
Mosquitto Broker
  ↓
Node-RED Middleware / Result API
  ↓
Result App
```

## App hiển thị

- Tổng lượt vào (IN)
- Tổng lượt ra (OUT)
- Số người đang có mặt (CURRENT)
- Giới hạn (MAX)
- Trạng thái CÒN CHỖ / ĐẠT GIỚI HẠN / VƯỢT GIỚI HẠN
- Số chỗ còn lại
- Sự kiện gần nhất
- Lịch sử sự kiện
- Biểu đồ CURRENT theo thời gian
- Trạng thái kết nối dữ liệu thật
- Thời gian cập nhật cuối

## API

Node-RED cung cấp:

```text
GET http://127.0.0.1:1880/api/people/result
```

API này chỉ đọc dữ liệu đã nhận từ MQTT.

## Chạy app

### Bước 1 — chạy Mosquitto

Broker ở:

```text
127.0.0.1:1883
```

### Bước 2 — chạy Node-RED

```powershell
node-red
```

Import lại file mới:

```text
node-red/flow.json
```

Sau đó **Deploy**.

Kiểm tra API:

```text
http://127.0.0.1:1880/api/people/result
```

### Bước 3 — chạy Wokwi

Build PlatformIO và chạy Wokwi như quy trình hiện tại.

Khi A→B hoặc B→A được xác nhận, ESP32 publish MQTT và app sẽ tự cập nhật.

### Bước 4 — mở Result App

Từ thư mục repository:

```powershell
py -m http.server 5500 -d result-app
```

Mở:

```text
http://127.0.0.1:5500
```

Nếu dùng máy khác trong cùng mạng, có thể chỉ định API bằng query string:

```text
http://<IP-PC>:5500/?api=http://<IP-PC>:1880/api/people/result
```

## Ý nghĩa khi báo cáo

Có thể trình bày tầng cuối như sau:

> Wokwi chỉ tạo tình huống cảm biến. ESP32 mới là nơi xác định IN/OUT và tính CURRENT. ESP32 publish kết quả qua MQTT. Node-RED nhận và chuẩn hóa dữ liệu, sau đó Result App chỉ đọc API để trình bày kết quả cuối cho người sử dụng. Vì vậy app không tham gia vào logic đếm và không làm sai bản chất đồ án IoT.
