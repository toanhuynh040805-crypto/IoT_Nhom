# Ma trận nghiệm thu (chưa đo thực tế)
| ID | Điều kiện | Quan sát cần lưu | Kết quả |
|---|---|---|---|
| T01 | Build WASM + ESP32 | log SUCCESS | Chưa chạy |
| T02 | MQTT kết nối, IN từ CURRENT 0 | Custom Chip, LCD, MQTT +1, run PASS | Chưa chạy |
| T03 | OUT từ CURRENT 1 | LCD về 0, OUT +1 | Chưa chạy |
| T04 | NORMAL_6 từ 0 MAX3 | 4 IN, 2 OUT; CURRENT2, từng sự kiện | Chưa chạy |
| T05 | OVER_4 từ 0 MAX3 | MAX ở 3, LED đỏ/còi ở 4 | Chưa chạy |
| T06 | TURN, JAM | Timeout, delta 0 | Chưa chạy |
| T07 | BOTH | Hủy lượt, kiểm tra cạnh đồng thời | Chưa chạy |
| T08 | NEAR | So sánh số đếm và giới hạn thuật toán | Chưa chạy |
| T09 | STOP / reset Wokwi | ABORTED / INTERRUPTED, boot_id | Chưa chạy |
| T10 | Restart Docker | Lịch sử context còn sau flush | Chưa chạy |
