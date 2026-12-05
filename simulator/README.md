# PeopleFlow — Mô phỏng 3D và Dashboard quản trị bổ sung

Module độc lập, không sửa firmware, Wokwi, Node-RED hoặc Result App gốc. Một lối đi chung, A và B cùng vách nối tiếp. Web tạo khoảng cách ảo, không cộng/trừ người. Bản build demo biên dịch trực tiếp src/main.cpp gốc thông qua lớp adapter RFC2217; chỉ thay dữ liệu đo tại ranh giới pulseIn khi chọn SIM. Wokwi vẫn chạy thuật toán, LCD/LED/còi và MQTT gốc. Không khẳng định slider HC-SR04 Wokwi thay đổi theo web: adapter thay giá trị đọc, không thay trạng thái linh kiện. REAL trở lại đọc cảm biến Wokwi. 

## Chạy trên Windows
1. Chạy Mosquitto như project cũ, cổng 1883. Chạy Node-RED nếu cần Dashboard/Result App cũ. Không chạy hai firmware ESP32 đồng thời trên cùng topic.
2. Mở thư mục **simulator/firmware** thành workspace VS Code riêng. Cài PlatformIO và Wokwi extension, build PlatformIO (hoặc pio run). Không xóa src/main.cpp ở root repo vì adapter include file đó. F1 → Wokwi: Start Simulator. Để tab simulator hiển thị khi demo. Wokwi RFC2217 cổng 4000; IoT Gateway kết nối host.wokwi.internal:1883 như cũ.
3. Mở PowerShell tại thư mục root repo:
```powershell
py -m venv simulator\.venv
.\simulator\.venv\Scripts\python.exe -m pip install -r simulator\requirements.txt
.\simulator\.venv\Scripts\python.exe simulator\server.py
```
4. Mở http://127.0.0.1:8090. Có thể mở Node-RED Dashboard cũ http://127.0.0.1:1880/dashboard/people-counter song song.
5. Bấm Khách vào/ra; mỗi frame gửi SIM id A B qua RFC2217 và chờ ESP32 xử lý vòng lặp rồi trả SIM_ACK id. Nếu lỗi ACK, kiểm tra build demo, tab Wokwi, cổng 4000 và không dùng một client RFC2217 khác cùng lúc. Nút REAL trả về slider cảm biến Wokwi. 

## Tính năng
- Mô hình WebGL Three.js, một lối đi, hai vùng phát hiện, nhân vật. Nếu CDN/WebGL không có, dùng sơ đồ 2D dự phòng có nhãn.
- 7 kịch bản đầu vào: vào, ra, 3 lượt vào, 4 lượt vào, quay đầu ở A, dừng A, hai vùng đồng thời. Không tạo kết quả giả. Mốc MAX=3 chỉ khi firmware đang có cấu hình đó; reset/đổi MAX trước kịch bản nếu cần.
- Backend nhận MQTT độc lập với Node-RED, SQLite lưu snapshot, event, cảnh báo và nhật ký lệnh; xem báo cáo theo ngày, biểu đồ theo giờ, CSV, xác nhận cảnh báo. Không reset DB khi reset ESP32.
- Trạng thái MQTT/heartbeat và ACK riêng biệt; retained message không được xem là chứng cứ online. MQTT nhận bản tin gốc, OUT event của firmware cũ có thể chứa CURRENT cũ; cột consistency đánh dấu, không sửa hoặc dựng dữ liệu. 
- Lệnh SET MAX / RESET đi qua topic cũ. ACK MQTT chỉ là broker ACK, không phải xác nhận firmware; theo dõi trạng thái và event để kiểm chứng.
- Server chỉ bind loopback; kiểm tra Host và Origin cho POST. Đây là local demo, không phải triển khai công cộng; broker/Node-RED cũ vẫn cần bảo mật khi đưa lên mạng.
- Dữ liệu SQLite tại simulator/data/people.sqlite3 (gitignored). Không có dữ liệu mẫu. Ngày báo cáo theo giờ địa phương máy chạy server. Số lượt là event nhận được, không đảm bảo đầy đủ khi MQTT mất mạng; heartbeat ghi mẫu, không tính như lượt khách.

## Kiểm thử
```powershell
.\simulator\.venv\Scripts\python.exe -m unittest discover -s simulator/tests -v
```
Bộ test SQLite kiểm tra retained, cảnh báo, dữ liệu sai lệch, lưu bền vững, thống kê và kiểm tra đầu vào. Chạy thử end-to-end trên VS Code/Wokwi trước báo cáo, không ghi kết quả khi chưa thử.
- Từ CURRENT=0, A→B mong đợi 1, B→A mong đợi 0. 
- MAX=3: vào 3 lượt thì MAX, vào thêm một lượt mới OVER_LIMIT. 
- Quay đầu ở A hoặc chỉ kích A rồi chờ timeout 30 giây mô phỏng: không đếm. Thời gian thực có thể khác tốc độ simulator.
- A+B đồng thời: kiểm tra thực tế; thuật toán cũ đọc tuần tự và chỉ xử lý hai cạnh cùng vòng lặp.
- Dừng broker: app báo mất kết nối, giữ số gần nhất, không giả dữ liệu.
- Khởi động lại server: lịch sử SQLite còn. Firmware gốc không lưu bộ đếm qua mất nguồn.
- Không thể xác nhận độ chính xác cảm biến vật lý hoặc hai người đi sát nhau chỉ từ mô hình này.

Tài liệu RFC2217: https://docs.wokwi.com/vscode/project-config#serial-port-forwarding
