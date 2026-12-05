# Thiết kế 4 tầng / 3P — Đề tài 52
## Phạm vi
Một lối đi chung, cảm biến A ngoài và B trong, đặt nối tiếp cùng vách. Hệ thống đếm theo thứ tự tín hiệu; không phải nhận dạng người hay cổng khóa vật lý. Mô phỏng có hình 2D ngay trong Wokwi. Không khẳng định xử lý được hai người đi sát hoặc ngược chiều.

## Kiến trúc 4 tầng
1. Physical: hai HC-SR04 nguyên bản và bộ kiểm thử Custom Chip độc lập, ESP32 chọn nguồn đọc xung, LCD 16×2, LED xanh/đỏ, buzzer.
2. Network: ESP32 Wi-Fi, MQTT, broker host.wokwi.internal:1883.
3. Middleware: Mosquitto, Node-RED (luồng run/status và lịch sử context), SQLite qua PeopleFlow cũ tùy chọn.
4. Application: Dashboard vận hành kịch bản, kết quả và lịch sử; Dashboard gốc/PeopleFlow giám sát số người.
3P: P1 thiết bị + kết nối, P2 broker + xử lý/lưu trữ, P3 ứng dụng.
## Giao tiếp
Dashboard → MQTT lab/cmd → ESP32 → UART2 S run_id scenario → chip; chip phản hồi START/DONE/STOP và sinh ECHO khi có TRIG. HC-SR04 nguyên bản GPIO5/18 A, GPIO19/23 B; bộ kiểm thử GPIO32/33 A, GPIO13/14 B; UART TX17/RX16. ESP32 đọc nguồn HC-SR04 khi không có kịch bản, nguồn kiểm thử khi chạy kịch bản; không nối chung ECHO. GND chung. ESP32 quyết định số đếm. MQTT lab/run gửi mã lượt, boot_id, baseline, delta mong đợi và kết quả. Đây là xác nhận cấp lượt, chưa có event_ack riêng từng sự kiện. 
## BOM phương án phần cứng (chưa mua, chưa báo giá)
| Linh kiện | SL | Vai trò |
|---|---:|---|
| ESP32 DevKitC V4 | 1 | Xử lý + Wi-Fi |
| HC-SR04 | 2 | Phát hiện A/B |
| LCD1602 I2C | 1 | Hiển thị số đếm |
| LED xanh + đỏ | 2 | Báo trạng thái |
| Điện trở 220 ohm | 2 | Hạn dòng LED |
| Buzzer tương thích mạch điều khiển | 1 | Cảnh báo |
| Chuyển mức logic hoặc cầu phân áp ECHO | 2 kênh | Bảo vệ GPIO 3,3 V |
| Bộ xử lý mức I2C nếu module kéo lên 5 V | 1 | Bảo vệ SDA/SCL |
| Breadboard, dây Dupont, cáp USB, giá đỡ | 1 bộ | Lắp mô hình |
| Nguồn 5 V phù hợp và driver buzzer nếu cần | 1 bộ | Kiểm tra dòng tải trước khi chọn |
| Khung lối đi | 1 | Tạo đường đi kiểm soát, không chặn lối thoát |
Giá chưa thu thập, không công bố tổng chi phí khi chưa xác định mã linh kiện và giá nhà cung cấp. GPIO không chịu 5 V trực tiếp; phải kiểm tra mức ECHO, I2C và dòng tải buzzer trước khi lắp. Không cấp tải lớn qua chân GPIO. Không dùng mô hình này làm hệ thống an toàn được chứng nhận.
## Kịch bản trình bày
- P1: mở Wokwi, chỉ hai HC-SR04 gốc, thao tác slider để đếm; đưa cả hai về 100 cm, chờ IDLE, mở Dashboard để chọn IN tự động. Nêu rõ Custom Chip là nguồn thử riêng.
- P2: chỉ ra MQTT lab/cmd, phản hồi lab/run; giải thích STARTING/RUNNING/COMPLETED và broker ACK khác phản hồi thiết bị.
- P3: reset từ Dashboard cũ trước khi chạy NORMAL_6, kiểm tra 4 IN/2 OUT, CURRENT 2 (giả sử baseline 0). Sau đó reset, MAX 3, chạy OVER_4 và quan sát LED/còi ở 4.
- Thử TURN hoặc JAM, xác nhận không đếm khi timeout. NEAR dùng để trình bày giới hạn chứ không tuyên bố đạt.
- Kết thúc mở lịch sử run_id, báo cáo số đo từ lần chạy thực, không điền số liệu dự kiến vào kết quả thực nghiệm.
## Bằng chứng kiểm tra mã
Bộ model_test.c và gate_model.h tại commit adc9b93e khớp Git blob SHA 06f59ce5976c0c0f1bd4d82a26ed31daff30b3b4 và 70933c3722dade044a8c73dade1daefef0211e2a. GCC chạy 7 kiểm tra mô hình tham chiếu: IN 1/0, OUT 0/1, NORMAL_6 4/2, OVER_4 4/0, TURN 0/0, JAM 0/0, BOTH 0/0. Không phải kết quả ESP32, Wokwi hoặc Docker. Chưa build WASM/ESP32 V2 trong môi trường này; ma trận acceptance.md để kiểm tra tại máy thực.
