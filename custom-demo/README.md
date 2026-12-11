# People Gate V3 + 3D — Nhóm 17, đề tài 52

Giữ nguyên 9 linh kiện và 20 dây (diagram.json chỉ khác thuộc tính âm lượng Buzzer từ 0.1 lên 1.0). Không Custom Chip, UART2, WASM hay GPIO mới. Bản gốc và PeopleFlow không đổi. Chỉ chạy một ESP32.

## Khởi động Windows
Cần VS Code + PlatformIO + Wokwi, Node.js LTS, Mosquitto. Dừng Wokwi cũ.
```powershell
cd D:\IoT\iot-people-counter
git pull origin main
cd custom-demo
powershell -ExecutionPolicy Bypass -File .\start.ps1
```
Hoặc double click START.bat. Script build ESP32, cài riêng Node-RED/Dashboard 2.0 vào .runtime lần đầu, dùng broker 1883 đang chạy hoặc khởi động Mosquitto, tự nạp flow cổng 11880, kiểm tra HTTP health, mở VS Code và Dashboard. Không sửa ~/.node-red, không import. Bấm F1 → Wokwi: Start Simulator trong custom-demo. Wokwi cần license/gateway phù hợp và kết nối broker local. Không tự bấm extension.
- Dashboard http://127.0.0.1:11880/people-lab/van-hanh
- Editor http://127.0.0.1:11880/
- Health http://127.0.0.1:11880/people-gate-api/health
- CSV http://127.0.0.1:11880/people-gate-api/export.csv

Dừng Wokwi, chạy STOP.bat để dừng Node-RED riêng. Broker giữ lại cho chương trình khác. Nếu 11880 bận, báo lỗi, không kill process khác. Log trong .runtime/node-red.log, node-red-error.log, mqtt.log, mqtt-error.log. Không xóa .runtime nếu muốn giữ lịch sử. Nếu muốn chạy lại không build, start.ps1 -SkipBuild. Flow cũ cổng 1880 không cần xóa; V3 độc lập.

## Hai chế độ
1. Thủ công mặc định: HC-SR04 A GPIO5/18, B GPIO19/23. A 25cm rồi B 25cm là vào; đưa hai cảm biến về 100cm giữa lượt. B rồi A là ra. LCD/LED/Buzzer nguyên vẹn; CURRENT=MAX thì LCD MAX, LED xanh; CURRENT>MAX thì đỏ/còi.
2. Kiểm thử tự động: MQTT gửi tên kịch bản; firmware sinh mẫu khoảng cách phần mềm, chạy cùng FSM, LCD/LED/Buzzer. Không tạo xung ECHO, không đổi slider HC-SR04, không gán số đếm trực tiếp. Hình người trên Dashboard dựa trên telemetry. Kết thúc về HC-SR04, đợi hai vùng trống. Hai chế độ dùng chung bộ đếm thử nghiệm; RESET trước khi đổi chế độ nếu muốn tách số liệu. Không dùng firmware lab để ghi số khách thực tế.
3. Dashboard có online từ telemetry không retained, ACK ứng dụng, khóa lệnh khi chạy, RESET/MAX/STOP, lưu tối đa 200 lượt và 250 sự kiện, CSV. Lịch sử context ghi đĩa định kỳ; có thể mất phần chưa flush khi tắt đột ngột.
4. IN, OUT, NORMAL_6 (4 vào 2 ra), OVER_4, TURN, JAM, BOTH, NEAR (chỉ quan sát). PASS xác nhận tổng delta, không chứng minh độ chính xác phần cứng. STOP không hoàn tác lượt đã đếm.

## Demo
RESET/MAX3; chỉnh hai HC-SR04 theo thứ tự A→B, sau đó B→A; kiểm tra LCD và Dashboard. RESET, chạy NORMAL_6; kỳ vọng 4/2/CUR2. RESET, chạy OVER_4; kỳ vọng cảnh báo ở 4. Xem lịch sử/CSV. Nếu có thời gian thử TURN/JAM (34–35 giây mô phỏng). Nói rõ kiểm thử phần mềm không phải phép đo cảm biến thật.

## Docker tùy chọn
Không chạy cùng start.ps1. Dừng broker local nếu trùng 1883, dừng Node-RED riêng nếu trùng 11880. docker compose up -d --build. Dashboard cùng URL. Không thay thế Wokwi. MQTT anonymous chỉ cho lab local.

## Âm thanh cảnh báo
Buzzer mô phỏng ở âm lượng 1.0, giữ nguyên GPIO27 và logic CURRENT > MAX. Nếu LED đỏ và LCD OVER nhưng không nghe tiếng, kiểm tra âm lượng VS Code/Windows và trạng thái âm thanh Wokwi. Dừng và chạy lại Wokwi sau khi cập nhật diagram.json; không cần build lại firmware chỉ vì thay âm lượng.

## Kiểm thử
node custom-demo/tests/flow_test.js từ repo; GCC chạy custom-demo/tests/model_test.c; GitHub Actions kiểm tra flow, mô hình, build PlatformIO. Xem acceptance.md. Chưa nghiệm thu V3 trên Wokwi thực tế. Các file C Custom Chip cũ trong chips chỉ tham khảo, không được nạp.

## Mô phỏng không gian 3D
Dashboard hiện có mô hình phối cảnh 3D chạy bằng Canvas và hình học 3 chiều tự xây dựng, không tải CDN, không cài Unity/Blender/Three.js và không thêm phần cứng. Xoay bằng kéo chuột hoặc thanh Góc xoay, thay đổi góc cao và thu phóng; có nút góc mặc định và nhìn từ trên. Mạch Wokwi, firmware, MQTT và bộ đếm V3 không đổi.
- AUTO_TEST: tọa độ x/x2, visible/second và mã lượt từ lab/run được nội suy để hiển thị nhân vật; chỉ dùng gói mới cùng boot_id. Khoảng cách và trạng thái lấy từ lab/telemetry. Không tự chạy bộ đếm trong trình duyệt.
- HC_SR04: chỉ hiển thị vùng cảm biến, số đo và đầu ra; không suy ra vị trí chính xác khi chỉ có hai số đo. Đèn/còi trên 3D phản ánh logic status, không xác nhận âm thanh thực tế.
- Offline hoặc dữ liệu tọa độ quá cũ: ẩn nhân vật. Mô hình không phải mô phỏng vật lý sóng siêu âm; kích thước và các hình linh kiện chỉ mang tính minh họa.
- Dừng Wokwi và Node-RED V3 bằng STOP.bat trước khi pull; START.bat tự nạp flow mới. Nếu firmware đã build đúng commit V3, dùng start.ps1 -SkipBuild để chỉ cập nhật Dashboard.
- Chạy `node custom-demo/tests/flow_test.js` để kiểm tra renderer và dữ liệu mẫu. Kiểm tra trực quan thực tế trong browser/Wokwi sau khi pull.

### Khắc phục xung đột đường dẫn HTTP
FlowFuse Dashboard dùng prefix `/people-lab`. API health và CSV được đặt ở prefix riêng `/people-gate-api` để tránh router Dashboard trả HTML thay JSON/CSV. Sau khi pull, dừng và khởi động Node-RED để nạp flow mới. Dashboard vẫn ở `/people-lab/van-hanh`; không xóa `.runtime` hoặc lịch sử. Nếu Git còn merge, hoàn tất merge commit trước khi pull tiếp.

### Widget 3D độc lập
FlowFuse Dashboard phân tích một `export default` duy nhất cho Vue ui-template. Tất cả hàm 3D nằm trong methods của pg-3d, sử dụng mounted/unmounted. Bảng điều khiển, lịch sử và CSV giữ ở pg-ui riêng; mô hình lỗi không làm mất bảng điều khiển. Sau pull, khởi động lại Node-RED và Ctrl+F5.

### Âm thanh và số thứ tự khách 3D
- Bấm Bật âm thanh nếu trình duyệt chưa cho phát; lần thao tác đầu tiên trên Dashboard cũng thử kích hoạt âm thanh. Còi Web Audio 1 kHz chỉ kêu khi telemetry mới xác nhận CURRENT > MAX. Tắt khi về ngưỡng, offline, tắt âm thanh hoặc tab bị ẩn; có thể bật lại khi cần. Còi GPIO27 độc lập, không thay đổi.
- Firmware bổ sung pass_index, direction, entry_no và entry_confirmed cho lab/run. Nhãn Khách #n dùng số lượt vào kế tiếp tính từ totalIn đầu mỗi lượt, đổi xanh sau khi ESP32 thực sự tăng totalIn. Không gán định danh cá nhân; lượt ra hoặc ca không xác định hướng không suy diễn số khách. RESET đặt lại thứ tự. Không đổi logic đếm.
- Bản này cần build lại ESP32 (START.bat hoặc start.ps1, không dùng -SkipBuild). Không cần thêm thiết bị/thư viện.
