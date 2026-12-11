# Nghiệm thu People Gate V3
| ID | Điều kiện | Kỳ vọng | Trạng thái |
|---|---|---|---|
| T01 | Mạch | 9 linh kiện, 20 dây, chỉ khác âm lượng Buzzer | Kiểm tra mã |
| T02 | start.ps1 | Build, broker, Node-RED health | Chưa chạy Windows |
| T03 | Wokwi | LCD, MQTT, online | Chưa chạy V3 |
| T04 | A→B rồi B→A | Đếm, LCD/MQTT | Chưa chạy |
| T05 | NORMAL_6 | ΔIN4 ΔOUT2 | Chưa chạy |
| T06 | OVER_4 từ 0 MAX3 | LED đỏ/còi, volume 1.0 | Chưa xác nhận âm thanh |
| T07 | TURN/JAM/BOTH | Không tăng | Chưa chạy |
| T08 | NEAR | Quan sát giới hạn | Chưa chạy |
| T09 | RESET/MAX/STOP | ACK ESP32 | Chưa chạy |
| T10 | CSV | Lịch sử thật | Chưa chạy |
| T11 | Tắt Wokwi | Offline sau 15s | Chưa chạy |
| T12 | Restart Node-RED | Lịch sử đã flush còn | Chưa chạy |

| T13 | Mô hình 3D, AUTO_TEST | Nhân vật theo run MQTT, vùng A/B theo telemetry | Chưa chạy browser |
| T14 | Thủ công / offline | Không suy đoán tọa độ người; offline ẩn nhân vật | Chưa chạy browser |
| T15 | Xoay / zoom / góc cao | Thay đổi camera, không thay đổi bộ đếm | Chưa chạy browser |

| T16 | HTTP API ngoài prefix Dashboard | GET /people-gate-api/health trả JSON; GET /people-gate-api/export.csv trả CSV | Đã kiểm tra cấu hình, chờ chạy Windows |

| T17 | FlowFuse widget 3D độc lập | Một export default, methods riêng, dashboard V3 không phụ thuộc renderer | Đã kiểm tra logic; chưa nghiệm thu trình duyệt |

| T18 | OVER_4 từ 0, MAX3, bật âm thanh | Khách #1–#4, xác nhận sau khi đếm; còi Dashboard kêu khi 4, tắt khi về 3 | Kiểm tra logic, chờ chạy Wokwi/browser |
