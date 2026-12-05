# People Gate V2 — Wokwi Custom Chip (Nhóm 17, đề tài 52)

Phiên bản bổ sung độc lập. Giữ nguyên src/main.cpp, simulator/PeopleFlow, Node-RED và mạch gốc. Giữ nguyên toàn bộ 9 linh kiện và 20 dây kết nối của diagram.json gốc trong diagram V2, kể cả hai HC-SR04 tiêu chuẩn. Mặc định ESP32 đọc HC-SR04 như trước; Custom Chip là bộ kiểm thử bổ sung, tạo xung ECHO trên một cặp đầu vào độc lập khi chạy kịch bản, **không tính số khách**. Không nối chung hai ngõ ECHO. Không dùng RFC2217 hoặc Python để điều khiển mô hình mới.

## 1. Build trên Windows
Dừng mô phỏng cũ trước để tránh hai ESP32 cùng topic. Tại thư mục gốc repo:
```powershell
cd custom-demo
```
Cài Wokwi CLI theo https://docs.wokwi.com/wokwi-ci/cli-installation (cài một lần; mở lại PowerShell nếu PATH chưa cập nhật).
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
code -n .
```
Script biên dịch C thành chips/people-gate.chip.wasm rồi build ESP32. WASM được sinh tại máy chạy build, không commit file nhị phân. Wokwi: Start Simulator trong workspace custom-demo. LCD phải hoạt động, Serial báo MQTT OK. Nếu không thấy chip, kiểm tra WASM và đúng wokwi.toml; không chạy bản gốc cùng lúc.

## 2. Chọn một môi trường
**Cách A: Dùng Mosquitto và Node-RED hiện có (khuyến nghị).**
Chạy Mosquitto cổng 1883 và Node-RED cổng 1880 như cũ. Cần @flowfuse/node-red-dashboard (Dashboard 2.0). Import custom-demo/node-red/flow.json (độc lập với flow cũ) một lần, Deploy. Mở http://127.0.0.1:1880/people-lab/van-hanh. Bản Node-RED local mặc định lưu run history RAM, có thể cấu hình localfilesystem.

**Cách B: Docker tùy chọn.**
Dừng Mosquitto local cổng 1883 trước. Mở Docker Desktop. Từ custom-demo:
```powershell
docker compose up -d --build
docker compose ps
```
Dashboard: http://127.0.0.1:11880/people-lab/van-hanh. Docker giữ lịch sử context trong volume (flush định kỳ, không đảm bảo giao dịch nếu mất điện). Flow Docker mount read-only, không chỉnh trực tiếp trên editor. MQTT mở loopback, anonymous chỉ dùng lab; không dùng công cộng. Nếu máy không cho Wokwi gateway tới port loopback, dùng broker local hiện có (cách A). Không chạy hai broker cùng cổng.

## 3. Demo
Chọn kịch bản trên Dashboard, ESP32 nhận MQTT, gửi UART2 S <run_id> <scenario> đến chip, chip phản hồi START, tự chạy, trả DONE. ESP32 báo STARTING/RUNNING/COMPLETED hoặc ABORTED/FAULT và so sánh chênh lệch số đếm. Khi không chạy kịch bản, chỉnh khoảng cách trực tiếp trên HC-SR04 A/B như bản gốc. Trong kịch bản, ESP32 chỉ đọc bộ tạo xung kiểm thử, không đọc hai HC-SR04 tiêu chuẩn. Sau khi kết thúc/dừng/lỗi, tự về HC-SR04 và đợi cả hai vùng trống trước khi đếm. Hai slider không tự di chuyển theo Custom Chip. START bị bỏ qua khi đang chạy hoặc FSM chưa IDLE; reset/MAX bị bỏ qua khi run đang hoạt động. Chờ RUNNING đúng run_id, xem chip, LCD và Dashboard cùng lúc. Dùng Dashboard cũ hoặc PeopleFlow để reset/MAX trước kịch bản. Khởi động lại Wokwi sẽ reset bộ đếm RAM như bản gốc.
| Scenario | Dự kiến |
|---|---|
| IN | IN +1 |
| OUT | OUT +1 nếu CURRENT>0, nếu không +0 |
| NORMAL_6 | 4 vào rồi 2 ra, delta CURRENT +2 |
| OVER_4 | 4 vào; nếu ban đầu 0 và MAX=3 thì vượt giới hạn |
| TURN | Đi tới A rồi quay đầu; chờ 34 giây mô phỏng, không tăng |
| JAM | Đứng ở A >30 giây, không tăng |
| BOTH | Hai vùng cùng phát hiện, không tăng theo giả định đồng thời |
| NEAR | Hai người gần nhau; chỉ quan sát, không chấm PASS |
PASS chỉ xác nhận delta IN/OUT và CURRENT, không chứng minh cảnh báo, sai số vật lý hoặc tính đúng từng lượt khi số lỗi triệt tiêu. Thử các kịch bản nhiều lần và ghi ảnh/log. Dùng STOP nếu cần hủy; nếu MQTT mất, chip có thể tiếp tục chạy theo thời gian mô phỏng. Kết quả hiển thị được cập nhật mỗi 2 giây khi MQTT online. Lịch sử đánh INTERRUPTED nếu phát hiện boot_id mới sau một run đang dở. Chưa có ACK/dedup từng event hoặc lưu bền vững bộ đếm firmware.

## 4. Kết nối
HC-SR04 A: TRIG5/ECHO18; B: TRIG19/ECHO23 (giữ nguyên VCC và GND). Bộ kiểm thử Custom Chip: TRIG_A GPIO32/ECHO_A GPIO33; TRIG_B GPIO13/ECHO_B GPIO14; UART2 TX17→chip RX, RX16←chip TX, GND chung. Serial hiển thị [HC-SR04] hoặc [AUTO_TEST]. Snapshot kết quả cuối lượt được đóng băng khi quay về chế độ thủ công. LCD/LED/Buzzer giữ chân gốc. Chip sử dụng khoảng cách 25/100 cm giả lập, vị trí hình vẽ chuẩn hóa không phải kích thước vật lý. MQTT host.wokwi.internal:1883, topic cũ giữ nguyên; thêm nhom17/people/lab/cmd và nhom17/people/lab/run (retained).
PeopleFlow cũ vẫn có thể xem dữ liệu MQTT và ghi SQLite; không dùng các nút RFC2217 với Custom Chip. Chỉ chạy một backend PeopleFlow nếu cần. Không bổ sung InfluxDB trong bản này.

## 5. Kiểm thử
Nếu có GCC: gcc -std=c99 -Wall -Wextra tests/model_test.c -o model_test.exe ; .\model_test.exe
Bộ kiểm tra mô hình tham chiếu 7 kịch bản, không thay cho build WASM, ESP32 và chạy Wokwi thật. Bản cập nhật hai nguồn tín hiệu cần build lại ESP32; nếu WASM đã có, không cần biên dịch chip lại. Bảng acceptance.md là checklist, không điền kết quả khi chưa thực hiện.
Tài liệu: https://docs.wokwi.com/guides/custom-chips-to-wasm ; https://docs.wokwi.com/chips-api/framebuffer ; https://docs.wokwi.com/chips-api/time
