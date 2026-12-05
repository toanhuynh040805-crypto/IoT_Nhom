# People Gate V2 — Giữ nguyên mạch gốc (Nhóm 17, đề tài 52)

Theo yêu cầu nhóm: diagram.json V2 giống hệt diagram.json gốc (9 linh kiện, 20 dây). Không thêm thiết bị, GPIO, Custom Chip hoặc UART2. Không cần WASI-SDK hay WASM. Các file Custom Chip cũ được giữ làm tham khảo, không được nạp trong wokwi.toml. Firmware gốc và PeopleFlow cũ không đổi.

## Chạy Windows
Dừng Wokwi cũ.
```powershell
cd D:\IoT\iot-people-counter
git pull origin main
cd custom-demo
powershell -ExecutionPolicy Bypass -File .\build.ps1
code -n .
```
Chọn Wokwi: Start Simulator. Mặc định đọc HC-SR04 A (5/18) và B (19/23), LCD, LED và còi giữ nguyên. Click từng cảm biến để chỉnh khoảng cách. A rồi B là vào; B rồi A là ra; đưa cả hai về 100cm giữa các lượt.

## Dashboard
Chạy Mosquitto (1883) và Node-RED (1880), cài Dashboard 2.0 nếu chưa có. Import custom-demo/node-red/flow.json rồi Deploy. Nếu đã import bản cũ, thay tab People Gate V2 Lab và các cấu hình Dashboard lab tương ứng hoặc cập nhật node Run result theo flow mới; không xóa flow chính. Dashboard http://127.0.0.1:1880/people-lab/van-hanh . Hoặc dùng Docker trong custom-demo (dừng broker local trùng 1883): docker compose up -d --build ; Dashboard http://127.0.0.1:11880/people-lab/van-hanh. Docker lưu context định kỳ vào volume; local mặc định RAM.

## Hai chế độ
- Thủ công mặc định: đọc xung TRIG/ECHO của hai HC-SR04 gốc. Không thêm thiết bị.
- Kiểm thử tự động: Dashboard MQTT gửi tên kịch bản; ESP32 sinh cặp khoảng cách theo thời gian bằng gate_model.h, dùng cùng FSM, LCD/LED/Buzzer/MQTT. Nguồn được ghi [AUTO_TEST] và Dashboard báo rõ kiểm thử phần mềm. Không phát xung ECHO giả, không điều khiển slider Wokwi, không trực tiếp gán số đếm. Mô hình người di chuyển hiển thị ở Dashboard qua telemetry. Khi hoàn tất/dừng/lỗi, quay lại HC-SR04; chờ cả hai vùng trống trước khi nhận cạnh mới. Kết quả lượt chạy cuối được giữ nguyên. Đây là firmware kiểm thử, không dùng tự động để ghi số đếm thực tế.
- Chỉ chạy một phiên ESP32. Reset/MAX trước khi chạy kịch bản; lệnh bị bỏ qua trong lượt tự động. START chỉ được nhận khi hai cảm biến trống và FSM IDLE. STOP hủy lượt, không hoàn tác số đếm đã phát sinh.

| Kịch bản | Mong đợi |
|---|---|
| IN | IN +1 |
| OUT | OUT +1 nếu CURRENT>0 |
| NORMAL_6 | 4 vào, 2 ra |
| OVER_4 | 4 vào; cảnh báo ở 4 nếu bắt đầu 0 và MAX=3 |
| TURN | Timeout, không đếm |
| JAM | Timeout, không đếm |
| BOTH | Cùng phát hiện, hủy |
| NEAR | Quan sát giới hạn, không chấm PASS |

MQTT topic cũ giữ nguyên, lab/cmd và lab/run tiếp tục dùng. Run PASS chỉ so sánh delta IN/OUT/CURRENT, không kiểm thử độ chính xác phần cứng. Chưa có kết quả chạy thực tế phiên bản này. Kiểm tra acceptance.md; GCC có thể chạy tests/model_test.c như trước.
