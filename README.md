# iot-nhom3-mqtt

Hệ thống IoT Nhóm 3 đo nhiệt độ và độ ẩm đất, điều khiển LED và xem lịch sử trên dashboard web. Arduino Uno đọc cảm biến và điều khiển LED. ESP32 trao đổi dữ liệu với Uno qua I²C, kết nối dashboard qua MQTT và ghi lịch sử vào Supabase.

## Sitemap và kết nối hệ thống

```mermaid
flowchart TD
    Uno["Arduino Uno"] <-->|I²C| Esp["ESP32"]
    Esp <-->|MQTT| Broker["EMQX Broker"]
    Esp -->|Ghi lịch sử| Db[("Supabase")]
    Broker <-->|MQTT qua WSS| Web["Trang web · index.html"]
    Db -->|Dữ liệu lịch sử| Web
    Web --> Dashboard["Dashboard<br/>Số đo, trạng thái và điều khiển LED"]
    Web --> Settings["Thiết lập<br/>Chế độ MANUAL/AUTO và các ngưỡng"]
    Web --> Stats["Thống kê (DB)<br/>Biểu đồ và lịch sử"]
```

## Cách chạy

1. Kết nối chân DATA của DHT11 với chân `D12`, tín hiệu analog của cảm biến độ ẩm đất với `A0` và LED với `D11` trên Arduino Uno. Uno dùng địa chỉ I²C `7` để giao tiếp với ESP32.
2. Trong Arduino IDE, cài thư viện DHT cho Uno, `WiFiManager` và `PubSubClient` cho ESP32. Chọn đúng bo rồi nạp sketch tương ứng. [Arduino Uno](MQTT_ArduinoUno/MQTT_ArduinoUno.ino) · [ESP32](MQTT_ESP32/MQTT_ESP32.ino)
3. Nếu ESP32 chưa có cấu hình Wi-Fi, kết nối vào mạng `Wifi_ESP32` và chọn mạng có Internet trên trang cấu hình. Có thể mở Serial Monitor ở `9600` baud để xem địa chỉ IP và trạng thái kết nối MQTT.
4. Mở dashboard bằng trình duyệt có Internet. Trên **Dashboard**, kiểm tra hai trạng thái **Broker: Đã kết nối** và **ESP32: Online**, sau đó xem số đo và thử nút **BẬT LED** hoặc **TẮT LED**. [index.html](index.html)

Nếu dùng dự án Supabase riêng, cập nhật URL và khóa publishable trong sketch ESP32 và `index.html`. Trong dự án đó, `sensor_logs` cần các cột `temp`, `soil`, `created_at` và `control_logs` cần `device_name`, `action`, `source`, `created_at`. Đặt giá trị mặc định cho `created_at` là thời điểm ghi. Quyền và chính sách RLS cần cho phép ESP32 thêm bản ghi và dashboard đọc các cột này.

## Luồng dữ liệu

1. Arduino Uno cập nhật nhiệt độ từ DHT11 và quy đổi tín hiệu analog của cảm biến đất thành phần trăm khoảng mỗi 2 giây. Khi ESP32 hỏi qua I²C, Uno trả về số đo gần nhất dưới dạng `T:28.5,S:60`.
2. Khi đã kết nối MQTT, ESP32 đọc Uno khoảng mỗi giây. ESP32 gửi bản tin JSON `{"temp":28.5,"soil":60}` lên EMQX ở lần đầu và khi nhiệt độ hoặc độ ẩm thay đổi. Dashboard nhận bản tin để cập nhật số đo và nhật ký sự kiện.
3. Sau lần gửi dữ liệu đầu tiên, ESP32 ghi số đo gần nhất vào `sensor_logs` khoảng mỗi 30 giây khi có Wi-Fi. Tab **Thống kê (DB)** đọc 30 bản ghi cảm biến mới nhất để vẽ biểu đồ và tính thống kê, cùng 20 bản ghi điều khiển LED mới nhất từ `control_logs`. Dashboard tự làm mới dữ liệu mỗi 30 giây và có nút **Làm mới dữ liệu**.

## Điều khiển LED và cảnh báo

- **MANUAL (mặc định)**. Chọn **BẬT LED** hoặc **TẮT LED** trên dashboard. ESP32 nhận lệnh qua MQTT rồi gửi `L1` hoặc `L0` cho Uno qua I²C.
- **AUTO**. Trong tab **Thiết lập**, chọn **Tự động** và bấm **Lưu & Đồng bộ tới ESP32**. ESP32 bật LED khi độ ẩm đất dưới ngưỡng và tắt khi độ ẩm bằng hoặc cao hơn ngưỡng. Ngưỡng mặc định là `30%`. Nút điều khiển trên dashboard vẫn gửi lệnh trong chế độ AUTO. Ở lần đọc tiếp theo, ESP32 áp dụng lại quy tắc theo độ ẩm.
- **Cảnh báo nhiệt độ**. Sau khi lưu thiết lập, dashboard dùng ngưỡng đã cấu hình để kiểm tra các bản tin cảm biến tiếp theo. Thẻ nhiệt độ hiện cảnh báo khi số đo bằng hoặc cao hơn ngưỡng, mặc định là `35 °C`.

Khi xử lý lệnh từ web hoặc tự đổi trạng thái trong chế độ AUTO, ESP32 gửi trạng thái LED lên MQTT và ghi sự kiện vào `control_logs` với nguồn `WEB` hoặc `AUTO`.

## Các topic MQTT chính

ESP32 dùng `broker.emqx.io` qua MQTT cổng `1883`. Dashboard kết nối tới cùng broker qua WebSocket bảo mật (WSS) cổng `8084`.

| Topic | Bên gửi | Nội dung |
| --- | --- | --- |
| `iot_nhom3/sensor` | ESP32 | JSON gồm `temp` (°C) và `soil` (%) |
| `iot_nhom3/status/led` | ESP32 | `1` là bật, `0` là tắt |
| `iot_nhom3/status/online` | ESP32 / broker | ESP32 gửi `online`. Broker gửi `offline` khi phát hiện mất kết nối. |
| `iot_nhom3/cmd/led` | Dashboard | `1` để bật, `0` để tắt |
| `iot_nhom3/config` | Dashboard | Chế độ, ngưỡng độ ẩm và ngưỡng nhiệt độ, ví dụ `AUTO,30,35` |

Broker giữ lại bản tin gần nhất trên các topic cảm biến, trạng thái và cấu hình. Khi đăng ký các topic này, dashboard có thể hiển thị số đo và trạng thái đã lưu ngay khi mở trang. ESP32 nhận lại cấu hình đã lưu khi kết nối lại.
