# People Gate – Webots 3D | Nhóm 17
Đề tài 52, nhóm 17. Giữ nguyên diagram.json (9 linh kiện / 20 dây), GPIO, LCD, LED, buzzer, MAX mặc định 3 và cảnh báo khi CURRENT > MAX. Phiên bản Webots duy nhất trên main. Toàn bộ phiên bản cũ (bao gồm People Gate V3) được lưu trên nhánh archive/people-gate-v3 để khôi phục khi cần. MQTT prefix nhom17/webots/; Node-RED 12880, userDir riêng. Broker Mosquitto local 1883 dùng chung, không dừng broker cũ.

## Kiến trúc 4 tầng
1. Perception: Webots mô phỏng một cửa, hai DistanceSensor cách 40cm, nhân vật di chuyển theo X; Wokwi ESP32 xử lý FSM và điều khiển mạch ban đầu.
2. Network: Python controller chuyển giá trị khoảng cách Webots qua MQTT, Wokwi kết nối Wi-Fi Wokwi-GUEST và host.wokwi.internal:1883.
3. Middleware: Node-RED nhận status/event ESP32, lưu lịch sử và truyền lệnh.
4. Application: dashboard HTTP riêng với IN/OUT/CURRENT/MAX, khoảng cách, FSM, nguồn, offline và lệnh điều khiển.

Webots dùng mô hình cảm biến khoảng cách generic và lookup table cm, không mô phỏng chi tiết sóng siêu âm. Dữ liệu đi vào hàm xử lý mẫu của firmware qua MQTT, KHÔNG thay đổi slider HC-SR04 hoặc mô phỏng xung ECHO. Chế độ MANUAL đọc GPIO thật trong Wokwi; hai chế độ tách nguồn. Không sử dụng dữ liệu giả để tăng bộ đếm. Chỉ ESP32 đếm. Chưa kiểm chứng khả năng phân biệt người sát nhau hoặc hai người song song; một luồng.

## Windows / cách chạy
Yêu cầu Webots R2025a hoặc bản tương thích, Python 3 tương thích Webots, Node.js, Mosquitto, VS Code + PlatformIO + Wokwi (local gateway).
1. Mosquitto: dùng broker 127.0.0.1:1883 đang chạy; nếu chưa, mở PowerShell khác và chạy & "C:\Program Files\mosquitto\mosquitto.exe" -v . Không khởi động lại V3.
2. Trong thư mục gốc iot-people-counter, chạy: py -m pip install -r requirements.txt . Webots Preferences > Python command phải dùng đúng Python đã cài paho-mqtt (kiểm tra py -c "import sys; print(sys.executable)").
3. Trong PowerShell riêng chạy: powershell -ExecutionPolicy Bypass -File .\start-node-red.ps1 . Mở http://127.0.0.1:12880/people-gate .
4. Mở thư mục gốc iot-people-counter bằng VS Code; PlatformIO: Build; F1 > Wokwi: Start Simulator. Đợi ESP32 ONLINE. Nếu gateway không kết nối local, kiểm tra license/gateway và broker. Không dùng broker public.
5. Mở webots/worlds/people_gate.wbt trong Webots. Chạy Real-time (không Fast), click 3D view; mặc định ESP32 ở WEBOTS. Chờ hai vùng trống rồi demo.
6. Phím 1: 1 lượt vào; 2: 1 lượt ra; 3: 4 lượt vào; 4: 4 vào 2 ra; 5: quay đầu trước B; X: hủy chuyển động, đổi session MQTT để ESP32 hủy lượt đang dở (không rollback lượt đã đếm). Lượt chạy nối tiếp; không nhận phím scenario mới khi đang chạy. Tốc độ đi bộ 0.55m/s; controller gửi mẫu khi đủ 0.05s (tối đa 20Hz, thực tế phụ thuộc bước 32ms và tốc độ mô phỏng). Nếu mô phỏng pause >1.2 giây, ESP32 hủy lượt đang dở.
7. Dashboard: chọn MANUAL để đọc trực tiếp hai HC-SR04 Wokwi; dùng RESET khi hai vùng trống trước mỗi kịch bản. Chuyển nguồn không reset tổng, nhưng phải chờ hai vùng trống. Lệnh gửi không đồng nghĩa xác nhận; xem status/event ESP32.
8. Dừng Webots, Wokwi và Ctrl+C terminal Node-RED riêng. Không dừng broker đang dùng chung. Dữ liệu lịch sử tối đa 200 bản ghi, lưu context theo chu kỳ Node-RED; mất điện có thể mất phần chưa flush.

## MQTT
- distance: "session sequence a_cm b_cm" (QoS0, không retained, tối đa 20Hz)
- status: JSON trạng thái ESP32 400ms
- event: JSON IN/OUT/RESET/SET_MAX/MODE
- cmd/reset: RESET; cmd/max: 1..999; cmd/mode: WEBOTS/MANUAL
Tất cả dưới nhom17/webots/. Firmware kiểm tra mẫu, sequence, timeout mất kết nối, không tự fallback sang cảm biến khác.

## Kiểm thử nghiệm thu
Từ thư mục gốc: g++ -std=c++11 tests/gate_test.cpp -o gate_test && ./gate_test (GCC).
- Reset, MAX3; phím 1 -> 1/0/1; phím 2 -> 1/1/0.
- Reset, phím 3 -> 4/0/4; LED đỏ và buzzer bật; phím 2 -> 4/1/3, tắt cảnh báo.
- Reset, phím 4 -> 4/2/2. Phím 5 không đếm; chờ FSM CLEAR sau timeout trước lượt tiếp theo. Hai cảm biến không thể xác định mọi trường hợp quay đầu/người sát nhau nếu tạo cùng chuỗi tín hiệu.
- Pause/mất MQTT giữa lượt -> hủy lượt dở, phải đợi clear. Hai vùng bật đồng thời -> bỏ lượt. OUT khi CURRENT=0 -> không âm.
- Thử mode MANUAL với slider A rồi B rồi clear, ngược lại. Không chạy Fast mode.
- Phiên bản V3 lưu trên nhánh archive/people-gate-v3, không nằm trên main. Bản Webots không publish vào nhom17/people/#.
- Kiểm tra thực tế Webots/Wokwi trên Windows là bắt buộc; chưa nghiệm thu tích hợp. Không phải hệ thống an toàn đếm người đã chứng nhận.

Tài liệu: https://cyberbotics.com/doc/reference/distancesensor ; https://docs.wokwi.com/guides/esp32-wifi

## Chuyển từ bản cũ
Tắt các mô phỏng và dịch vụ Node-RED cũ; giữ lại broker MQTT nếu đang chạy. Kiểm tra git status trước khi git pull --ff-only origin main. Không dùng git clean -fdx hoặc reset --hard; các thư mục runtime/venv cũ có thể còn trên máy và không nên xóa nếu chứa dữ liệu cần giữ. World mới ở webots/worlds/people_gate.wbt ngay tại gốc repo. Bản chính hiện có dashboard cơ bản và lịch sử sự kiện; biểu đồ, CSV và nhãn thứ tự khách từ V3 chưa được tích hợp vào Webots.

## Mô hình cafe 3D
Không gian cutaway có sàn lát, khung cửa, quầy cafe, bàn ghế, cây, biển chỉ dẫn, nhân vật có tay/chân chuyển động và xoay mặt theo chiều đi. A–B vẫn 40 cm, hai sensor generic và boundingObject thân khách giữ nguyên. Các trang trí chỉ là hình học hiển thị, không thêm thiết bị IoT hoặc vật cản trong vùng đo. Đèn 3D và HUD đọc trạng thái ESP32 qua MQTT, không tự đếm: xanh còn chỗ, vàng đạt giới hạn (chỉ là hiển thị 3D; LED vật lý vẫn xanh), đỏ vượt, xám khi mất dữ liệu. Bản cập nhật chỉ cần mở lại Webots, không build lại Wokwi nếu đã dùng firmware main. Kiểm tra trên Webots R2027a ở Real-time; hình ảnh và đồng bộ tốc độ mới cần nghiệm thu thực tế.

## Reset và xác nhận lệnh
Dashboard gửi QoS1 không retained, payload id|value. Firmware đăng ký từng topic cmd/reset, cmd/max, cmd/mode, ghi [CMD] trong Serial Monitor và phản hồi cmd_id/cmd_action/cmd_result trong status. Dashboard chỉ báo thành công khi nhận xác nhận đúng mã. Reset giữ MAX và lịch sử; dừng Webots bằng X trước khi Reset. Sau cập nhật này phải build lại Wokwi, khởi động lại Node-RED và Ctrl+F5 trình duyệt.

## Âm thanh cảnh báo Dashboard
Bấm "Bật âm thanh cảnh báo" một lần sau khi mở/tải lại Dashboard để trình duyệt cho phép Web Audio. Còi 1 kHz phát khi ESP32 online và CURRENT > MAX, tự tắt khi CURRENT <= MAX, khi mất kết nối hoặc nhấn tắt âm thanh. Audio watchdog ngừng còi nếu không có lần làm mới trạng thái trong khoảng 2.8 giây. Buzzer GPIO27 Wokwi hoạt động độc lập; không thêm linh kiện. Âm thanh có thể bị hệ điều hành/trình duyệt hạn chế khi chạy nền. Chỉ cần khởi động lại Node-RED và Ctrl+F5 nếu đã build firmware của bản sửa Reset trước đó.
