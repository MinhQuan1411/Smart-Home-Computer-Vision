# Smart Home Computer Vision – Cửa thông minh & nhà thông minh với ESP32, MediaPipe và LabVIEW

Đồ án môn **Thị giác máy tính**: mô hình nhà thông minh có **cửa chính**, **cửa garage**, **cửa bí mật** và hệ thống **cảnh báo cháy/gas**. Trung tâm điều khiển là **ESP32**. Máy tính đảm nhận phần thị giác:

- **Python + MediaPipe**: phát hiện khuôn mặt qua webcam, rồi gửi lệnh mở/đóng cửa xuống ESP32 qua cổng Serial.
- **LabVIEW + NI Vision Acquisition (IMAQdx)**: giao diện giám sát hiển thị camera, gửi lệnh qua VISA Serial và nhận dữ liệu cảm biến dạng CSV.
- **ESP32**:
  - đọc cảm biến siêu âm (kích chân TRIG qua bộ mở rộng I2C PCF8574), DHT, MQ-2 và cảm biến lửa;
  - điều khiển servo 180°, servo 360°, motor DC qua L298N, quạt và buzzer.

> Đây là mã nguồn của một đồ án học tập. Thư mục `firmware/` lưu **nhiều phiên bản và sketch thử nghiệm** theo quá trình phát triển, chưa phải một firmware hợp nhất. Xem mục [Khuyết điểm](#7-khuyết-điểm-chưa-khắc-phục).

---

## 👥 Sinh viên thực hiện

| STT | Họ và tên | GitHub |
|:-:|---|---|
| 1 | Lại Đỗ Minh Quân | [@MinhQuan1411](https://github.com/MinhQuan1411) |
| 2 | Nguyễn Vũ Thanh | [@JustStarbon112](https://github.com/JustStarbon112) |
| 3 | Hồ Ấn Triệu | [@HoAnTrieu](https://github.com/HoAnTrieu) |
| 4 | Nguyễn Thị Thủy Tiên | [@ohgum998-max](https://github.com/ohgum998-max) |

## 1. Kiến trúc hệ thống

```mermaid
flowchart TB
    subgraph PC["💻 MÁY TÍNH (Windows)"]
        W["📷 Webcam"] --> PYF["🐍 Python · OpenCV + MediaPipe Face Detection<br/>phát hiện mặt → mở cửa, giữ 10 s → đóng"]
        C2["📷 Camera"] --> LVI["🧩 LabVIEW · IMAQdx Grab<br/>nút cửa / quạt · hiển thị nhiệt độ / gas"]
    end
    subgraph ESP["🎛️ ESP32"]
        D1["🚪 Cửa chính: servo 180°<br/>38° ↔ 135° · quay mượt 1°/20 ms"]
        D2["🚗 Cửa garage<br/>motor DC + L298N (chạy theo thời gian)"]
        D3["🕵️ Cửa bí mật<br/>servo 360° + 2 công tắc hành trình"]
        US["📏 2 × siêu âm<br/>TRIG qua PCF8574 0x20 · ECHO vào GPIO<br/>máy trạng thái tự mở / đóng"]
        ENV["🌡️ DHT11/22 · MQ-2 · cảm biến lửa<br/>→ quạt 12 V · buzzer · quạt RF300"]
    end
    PYF -->|"'o' / 'c' · UART 115200"| ESP
    LVI -->|"lệnh · UART 9600"| ESP
    ESP -->|"CSV · UART 9600"| LVI

    classDef input fill:#E3F2FD,stroke:#1E88E5,stroke-width:2px,color:#0D47A1
    classDef ctrl fill:#E8F5E9,stroke:#43A047,stroke-width:2px,color:#1B5E20
    classDef comm fill:#FFF8E1,stroke:#F9A825,stroke-width:2px,color:#E65100
    classDef proc fill:#EDE7F6,stroke:#5E35B1,stroke-width:2px,color:#311B92
    classDef store fill:#E0F7FA,stroke:#00ACC1,stroke-width:2px,color:#006064
    classDef out fill:#FFEBEE,stroke:#E53935,stroke-width:2px,color:#B71C1C
    class W,C2,US input
    class PYF,LVI proc
    class D1,D2,D3,ENV out
    style PC fill:#F8FAFC,stroke:#94A3B8,stroke-width:1px,stroke-dasharray:5 3,color:#334155
    style ESP fill:#F8FAFC,stroke:#94A3B8,stroke-width:1px,stroke-dasharray:5 3,color:#334155
```

<sub>🟦 Đầu vào / cảm biến · 🟩 Vi điều khiển / bộ điều khiển · 🟨 Truyền thông · 🟪 Xử lý / AI · 🩵 Lưu trữ / Cloud · 🟥 Đầu ra / cơ cấu chấp hành</sub>

## 2. Cấu trúc thư mục

| Đường dẫn | Nội dung |
|---|---|
| `python/Code_test_DoAnThiGiacMayTinh.py` | Phát hiện khuôn mặt bằng MediaPipe, điều khiển cửa qua Serial |
| `python/requirements.txt` | `opencv-python`, `mediapipe==0.10.14`, `pyserial` |
| `labview/GiaoDienThiGiacMayTinh.vi` | Giao diện LabVIEW (IMAQdx camera + VISA Serial) |
| `firmware/main/He_Thong_Cua_V3/` | **Bản tích hợp mới nhất (V3.1)**: cửa chính + garage tự động bằng siêu âm |
| `firmware/main/Test_ToanBo_Fixed/` | Firmware cho **LabVIEW**: lệnh dạng chữ, gửi CSV cảm biến mỗi 500 ms |
| `firmware/main/Test_ToanBo/` | Nhà thông minh qua Serial Monitor: 2 cửa, quạt, RF300, DHT, gas, lửa, buzzer |
| `firmware/main/Cua_Garage/` | Cửa garage riêng: máy trạng thái, homing khi khởi động, tự đóng sau 15 s |
| `firmware/main/Code_MainDoor/` | Cửa chính servo 180° quay mượt (nhận `o`/`c` từ Python) |
| `firmware/main/ThiGiac_OpenDoor/` | Cửa servo 360° + công tắc hành trình, nhận `o`/`c`/`s` từ Python |
| `firmware/main/Code_CuaBiMat/` | Cửa bí mật: servo 360° bằng LEDC, công tắc hành trình, timeout 10 s |
| `firmware/tests/Cambien2_Door/` | Thử 2 cảm biến siêu âm qua PCF8574, đếm thời gian người/xe đứng chờ |
| `firmware/tests/CODE_SERVO_DOOR/` | Thử servo 360° + công tắc (ESP32 core 3.x); `note1.txt`: ghi chú dây và góc |
| `firmware/tests/Codes_KiemTra_SERVO_180/` | 3 sketch hiệu chỉnh góc servo 180° (quét góc, nhập tay, quay mượt) |
| `firmware/tests/Quat_MotorF280/`, `testmotor140/` | Thử motor F280 qua L298N: 5 cấp tốc độ, thuận/nghịch |
| `firmware/tests/DieuKhienMotor-RF300/` | Bật/tắt motor RF300 qua module MOSFET |

## 3. Cách hoạt động chi tiết

### 3.1 Thị giác máy tính (Python)
1. Mở webcam `cv2.VideoCapture(0)`, lật ảnh ngang và chuyển BGR → RGB.
2. Chạy **MediaPipe Face Detection** (model BlazeFace) với `min_detection_confidence = 0.6`.
3. Khi phát hiện khuôn mặt: vẽ khung `FACE DETECTED`. Nếu chưa có chu kỳ mở cửa nào đang chạy, chương trình tạo **thread nền**:
   - gửi `'o'` (mở cửa);
   - `sleep(10)`;
   - gửi `'c'` (đóng cửa).

   Nhờ chạy trên thread riêng, khung hình video không bị đứng trong 10 s chờ.
4. Không có mặt thì hiện `STATUS: SCANNING...`. Nhấn `q` để thoát.

Lệnh `'o'`/`'c'` khớp với các firmware `Code_MainDoor`, `ThiGiac_OpenDoor`, `He_Thong_Cua_V3` và `Test_ToanBo`.

### 3.2 Giao diện LabVIEW
- Lấy hình từ camera bằng **NI-IMAQdx**: `IMAQdx Open Camera` → `Configure Acquisition` → `Grab2`, rồi hiển thị trên Front Panel.
- Cấu hình cổng nối tiếp bằng `VISA Configure Serial Port` để làm việc với firmware `Test_ToanBo_Fixed` (9600 baud):
  - **LabVIEW gửi** (mỗi lệnh kết thúc bằng `\n`): `OPEN_DOOR`, `CLOSE_DOOR`, `STOP_DOOR`, `FAN_BED_ON/OFF`, `FAN_LIVING_ON/OFF`.
  - **ESP32 gửi về** mỗi 500 ms: `TEMP,HUM,GAS,FIRE,GAS_ALARM`, ví dụ `28.5,65.2,120,0,0`. Lỗi DHT được báo bằng giá trị `-1`.
- Cần cài **LabVIEW**, **NI Vision Acquisition Software** và **NI-VISA**.

### 3.3 Hệ thống 2 cửa tự động – `He_Thong_Cua_V3` (V3.1)
- **Đo khoảng cách**:
  - Hai cảm biến siêu âm dùng chung bộ mở rộng **PCF8574** (I2C 0x20, SDA 15 / SCL 22) để phát xung TRIG: bit `0x01` cho garage, `0x02` cho cửa chính.
  - Mỗi cảm biến có chân ECHO riêng: GPIO35 (garage) và GPIO16 (cửa chính).
- **Lọc nhiễu trung vị 3 mẫu**:
  - Mỗi chu kỳ 300 ms đo 3 lần; lần đo bị timeout (25 ms) được ghi thành 999 cm, tức "không có vật".
  - Lấy giá trị **ở giữa** của 3 lần đo, nên một lần dội sai đột biến bị loại bỏ.
- **Máy trạng thái** (riêng cho mỗi cửa): `CLOSED → WAITING_OPEN → OPEN → WAITING_CLOSE`.
  - Có vật gần (xe < 10 cm, người < 20 cm) **liên tục 10 s** thì mở cửa. Vật rời đi trước 10 s thì quay lại trạng thái đầu.
  - Vật rời đi **liên tục 10 s** thì đóng cửa. Vật quay lại trong lúc chờ thì giữ cửa mở.
- **Cửa chính (servo 180°, GPIO26)**: quay mượt **không chặn**, mỗi 20 ms tăng hoặc giảm 1°, từ 38° (đóng) đến 135° (mở). Có thể vừa quay vừa đọc cảm biến.
- **Cửa garage (L298N: IN3 14, IN4 27, ENB 12)**: dùng PWM LEDC 5 kHz, 8 bit. Mở ở tốc độ 255 trong 900 ms, đóng ở 180 trong 800 ms. Motor được tắt bằng bộ hẹn giờ không chặn.
- **Lệnh tay qua Serial**: `g`/`h` mở/đóng garage, `o`/`c` mở/đóng cửa chính.

### 3.4 Cửa bí mật – servo 360° + công tắc hành trình
- Servo 360° không điều khiển góc mà điều khiển chiều quay.
  - `Code_CuaBiMat` dùng LEDC 50 Hz, 10 bit với duty: dừng 77, tiến 40, lùi 115.
  - `ThiGiac_OpenDoor` dùng `write(90/0/180)`.
- Servo quay cho tới khi chạm **công tắc hành trình** (GPIO19 = mở, GPIO21 = đóng; INPUT_PULLUP, chạm thì đọc LOW) rồi dừng.
- `Code_CuaBiMat` có **timeout 10 s chống kẹt**.
- `ThiGiac_OpenDoor` tự **tìm về vị trí đóng** khi khởi động.

### 3.5 Nhà thông minh & an toàn – `Test_ToanBo`
- Đọc DHT11 (GPIO4) mỗi 2 s. Cảm biến lửa ở GPIO32 (LOW = có lửa). MQ-2 analog ở GPIO34, ngưỡng **1500** (giá trị ADC thô).
- Phát hiện **lửa hoặc gas** thì bật **quạt hút 12 V** (GPIO33) và **buzzer** (GPIO13), đồng thời in cảnh báo mỗi 3 s.
- Lệnh: `m/d/s/r` cho cửa bí mật, `o/c` cho cửa mượt, `f1/f10` bật/tắt quạt 12 V, `f2/f20` bật/tắt RF300 (GPIO25).

### 3.6 Bảng chân chính (theo `He_Thong_Cua_V3` và `Test_ToanBo`)

| Thiết bị | GPIO |
|---|---|
| PCF8574 SDA / SCL | 15 / 22 |
| ECHO siêu âm garage / cửa chính | 35 / 16 |
| L298N garage IN3 / IN4 / ENB | 14 / 27 / 12 |
| Servo cửa chính 180° | 26 (V3.1), 19 (`Code_MainDoor`) |
| Servo cửa bí mật 360° | 18 |
| Công tắc hành trình mở / đóng | 19 / 21 |
| DHT / MQ-2 / cảm biến lửa | 4 / 34 / 32 |
| Quạt 12 V / RF300 / buzzer | 33 / 25 / 13 |
| Motor F280 (L298N IN1 / IN2 / ENA) | 23 / 17 / 5 |

## 4. Phần cứng
- ESP32 DevKit (30/38 chân), PCF8574, 2 × HC-SR04 (ECHO 5 V nên qua phân áp trước khi vào ESP32).
- Servo 180° (MG996R/SG90), servo 360°, 2 công tắc hành trình.
- L298N + motor DC (garage, F280); module MOSFET cho quạt 12 V và motor RF300.
- DHT11/DHT22, MQ-2, cảm biến lửa, buzzer.
- Webcam USB, nguồn 5 V riêng cho servo và 12 V cho motor/quạt (nối chung GND với ESP32).

## 5. Cài đặt và chạy

### Firmware
1. Dùng Arduino IDE với board **ESP32 (Espressif) core 2.0.17**. Các sketch dùng `ledcSetup`/`ledcAttachPin` chỉ chạy trên core 2.x; riêng `CODE_SERVO_DOOR` dùng `ledcAttach` của core 3.x.
2. Cài thư viện: **ESP32Servo**, **DHT sensor library** (Adafruit). `Wire` có sẵn.
3. Mở thư mục sketch cần dùng (ví dụ `firmware/main/He_Thong_Cua_V3`), chọn cổng COM rồi nạp. Thử bằng Serial Monitor ở 115200 baud (`Test_ToanBo_Fixed` dùng 9600).

### Python
```bash
cd python
pip install -r requirements.txt
# Sửa SERIAL_PORT = 'COM3' trong file cho đúng cổng của ESP32 (xem Device Manager)
python Code_test_DoAnThiGiacMayTinh.py
```
Nạp `Code_MainDoor`, `ThiGiac_OpenDoor` hoặc `He_Thong_Cua_V3` vào ESP32 trước. **Đóng Serial Monitor của Arduino** vì một cổng COM chỉ mở được bởi một chương trình.

### LabVIEW
Nạp `Test_ToanBo_Fixed`, mở `labview/GiaoDienThiGiacMayTinh.vi`, chọn camera và cổng VISA, rồi bấm Run.

## 6. Kết quả đạt được
- Phát hiện khuôn mặt thời gian thực bằng MediaPipe trên CPU, mở/đóng cửa tự động qua Serial mà không làm đứng hình.
- Hai cửa tự động bằng cảm biến siêu âm, có **lọc trung vị** chống nhiễu và **máy trạng thái** có thời gian xác nhận, tránh mở cửa nhầm khi chỉ có người đi ngang.
- Servo cửa chính quay mượt, không giật, và không chặn vòng lặp (V3.1).
- Cửa bí mật dừng chính xác bằng công tắc hành trình, có timeout chống kẹt.
- Cảnh báo cháy/gas tự bật quạt hút và còi. Giao diện LabVIEW hiển thị camera và số liệu cảm biến.

## 7. Khuyết điểm chưa khắc phục

**Thị giác máy tính / bảo mật**
1. **Chỉ *phát hiện* khuôn mặt, chưa *nhận diện* danh tính.** Bất kỳ ai, kể cả người lạ, đứng trước camera đều làm cửa mở.
2. **Không chống giả mạo**: một tấm ảnh hoặc màn hình điện thoại có mặt người cũng kích hoạt được, vì không có kiểm tra liveness.
3. **Mở cửa chỉ dựa trên một khung hình.** Không có bỏ phiếu qua nhiều khung hay ngưỡng kích thước khuôn mặt, nên mặt ở xa hoặc phát hiện sai trong một khung vẫn làm cửa mở.

**Giao tiếp máy tính ⇄ ESP32**
1. **Điều khiển vòng hở**: Python chỉ gửi `'o'`/`'c'` mà không đọc phản hồi. Nếu cửa kẹt hoặc ESP32 khởi động lại thì phần mềm không biết.
2. **Cổng `COM3` ghi cứng** trong code. Nếu mở Serial thất bại, chương trình vẫn chạy camera nhưng không điều khiển được gì, chỉ in một dòng lỗi lúc khởi động.
3. Có **tranh chấp thời gian nhỏ**: cờ `door_timer_active` được bật bên trong thread chứ không phải trước khi tạo thread, nên trong vài mili-giây có thể khởi tạo 2 chu kỳ mở cửa.
4. Lệnh là ký tự đơn, không có ký tự kết thúc, checksum hay ACK. `Test_ToanBo` đọc lệnh bằng `readStringUntil('\n')`, nên lệnh `'o'` từ Python chỉ được xử lý sau khi hết timeout 1 s.
5. Python dùng API cũ `mp.solutions`, vốn được MediaPipe xếp vào nhóm *legacy* và có thể không còn trong các bản mới. Vì vậy repo ghim `mediapipe==0.10.14`.

**Firmware**
1. **Chưa hợp nhất thành một firmware.** Mỗi sketch gán chân khác nhau, ví dụ GPIO19 lúc là servo (`Code_MainDoor`), lúc là công tắc hành trình (`ThiGiac_OpenDoor`). Mỗi lần chuyển chức năng phải nạp lại code và đổi dây.
2. **Lẫn lộn phiên bản core ESP32**: đa số sketch dùng API LEDC của core 2.x, riêng `CODE_SERVO_DOOR` dùng API core 3.x, nên không thể biên dịch tất cả trên cùng một core.
3. **Thông số không thống nhất giữa các bản**: baud 115200 và 9600 (bản LabVIEW); DHT11 (`Test_ToanBo`) và DHT22 (`Test_ToanBo_Fixed`); tốc độ và thời gian chạy garage 255/900 ms (V3.1) so với 130/400 ms (`Cua_Garage`).
4. **Cửa garage chạy theo thời gian, không có cảm biến vị trí.** Khi pin yếu, ma sát thay đổi hoặc tải khác đi, cửa dễ mở thiếu hay đóng quá. Không có cách nào biết cửa thật sự đang ở đâu.
5. **Thiếu timeout ở một số bản cửa bí mật**: `ThiGiac_OpenDoor`, `CODE_SERVO_DOOR` và `Test_ToanBo` quay cho tới khi chạm công tắc. Nếu công tắc hỏng hoặc đứt dây, servo quay mãi.
6. **Vòng lặp chặn**:
   - `Code_CuaBiMat`/`CODE_SERVO_DOOR` dùng `while` chờ công tắc, nên trong lúc cửa chạy không nhận được lệnh dừng khẩn cấp;
   - `moveSmooth()` trong `Code_MainDoor`/`Test_ToanBo` chặn khoảng 2 s mỗi lần quay;
   - `Cua_Garage` chặn `setup()` trong lúc homing.
7. **V3.1 vẫn chưa thực sự không chặn**: mỗi chu kỳ gọi `pulseIn` 6 lần, mỗi lần tối đa 25 ms, tức tới khoảng 150 ms. Trong thời gian đó servo đứng yên, nên chuyển động có thể hơi giật khi không có vật phía trước.
8. **Phải đứng chờ 10 s cửa chính mới mở** (V3.1), khá chậm khi dùng thật. Ngưỡng 10 cm và 20 cm được chọn theo mô hình, chưa hiệu chuẩn.
9. **MQ-2 dùng ngưỡng ADC thô 1500**, chưa quy đổi ra ppm, chưa có thời gian làm nóng cảm biến và chưa có trễ (hysteresis). Còi có thể bật/tắt liên tục quanh ngưỡng.
10. **GPIO12 là chân strapping của ESP32** nhưng đang dùng làm ENB của L298N. Nếu chân này bị kéo lên mức cao lúc cấp nguồn (ví dụ vẫn còn jumper ENB nối 5 V), ESP32 có thể không khởi động được.
11. `Test_ToanBo_Fixed`: lệnh `STOP_DOOR` dùng `doorServo.read()`, vốn chỉ trả lại góc đã ra lệnh gần nhất chứ không dừng được servo giữa chừng. Lệnh không hợp lệ bị bỏ qua mà không báo lỗi.
12. Lỗi nhỏ trong log và chú thích:
    - `Cambien2_Door` in "Không có người" ngay trong lúc đang đếm thời gian có người;
    - hằng `GARAGE_CLOSE_DISTANCE` được khai báo nhưng không dùng;
    - chú thích chân quạt trong `Test_ToanBo` ghi chân 12 nhưng code dùng GPIO33.

## 8. Hướng tối ưu & phát triển

**Thị giác máy tính**
- Nâng từ *phát hiện* lên **nhận diện danh tính**:
  - căn chỉnh khuôn mặt bằng landmark;
  - trích embedding (SFace, ArcFace hoặc FaceNet), rồi phân loại bằng SVM hoặc ngưỡng cosine;
  - thêm lớp "người lạ" để ghi nhật ký và chụp ảnh cảnh báo.
- Thêm **chống giả mạo (liveness)**: phát hiện chớp mắt (EAR từ Face Mesh), yêu cầu quay đầu, hoặc dùng camera hồng ngoại/độ sâu.
- Chỉ mở cửa khi **N khung liên tiếp** cùng đồng ý và khuôn mặt đủ lớn (đủ gần cửa).
- Chuyển sang **MediaPipe Tasks API** (`FaceDetector`) hoặc YuNet của OpenCV để tránh API cũ.
- Tích hợp nhận diện biển số xe (OCR) cho cửa garage thay vì chỉ dựa vào khoảng cách.

**Giao tiếp**
- Thiết kế giao thức có khung: `<CMD:OPEN>\n`, ESP32 trả `ACK`/`STATE:OPEN` và có checksum. Python và LabVIEW hiển thị trạng thái thật của cửa.
- Tự dò cổng COM theo VID/PID và đọc cấu hình từ file `config.json` (cổng, baud, thời gian giữ cửa, ngưỡng).
- Thêm **Wi-Fi/MQTT** (hoặc HTTP) để điều khiển và giám sát từ xa, kết hợp dashboard (Node-RED, Home Assistant) và thông báo điện thoại khi có cháy/gas.

**Firmware**
- **Hợp nhất một firmware duy nhất** với bảng chân chung (`pins.h`), mỗi thiết bị là một module có máy trạng thái riêng, hoàn toàn không chặn.
- Đo siêu âm không chặn bằng ngắt ECHO (`attachInterrupt` + `micros()`), hoặc chuyển sang cảm biến ToF VL53L0X. Thêm **trễ (hysteresis)** và lọc EMA sau bộ lọc trung vị.
- Thêm **công tắc hành trình hoặc encoder** cho cửa garage. Homing không chặn. Giới hạn dòng hoặc phát hiện kẹt motor.
- Thêm timeout cho mọi chuyển động servo 360°. Thêm lệnh dừng khẩn cấp hoạt động được trong lúc cửa đang chạy.
- Chuyển hết sang API LEDC của **core 3.x** (`ledcAttach`) và bật **watchdog** (`esp_task_wdt`).
- Hiệu chuẩn MQ-2: làm nóng 24–48 h, tính Rs/R0, quy đổi ra ppm, đặt ngưỡng kép (cảnh báo / nguy hiểm). Dùng DHT22 hoặc SHT31 cho chính xác.
- Đổi ENB của L298N khỏi GPIO12 (ví dụ sang GPIO25 hoặc GPIO32). Dùng mạch chuyển mức hoặc phân áp cho ECHO 5 V.

## 🔐 Lỗ hổng còn tồn tại & hướng khắc phục (dành cho người tải về sử dụng)

> Đánh giá tĩnh mã nguồn ngày 13/12/2026. Dự án phục vụ **học tập**, chưa được kiểm thử bảo mật để dùng trong môi trường thật. Nếu tải về sử dụng, hãy đọc bảng dưới và khắc phục các mục 🔴 trước khi triển khai.

| # | Lỗ hổng | Vị trí | Mức | Rủi ro | Cách khắc phục |
|:-:|---|---|:-:|---|---|
| 1 | Cửa mở cho **bất kỳ khuôn mặt nào**, kể cả ảnh chụp | `python/Code_test_DoAnThiGiacMayTinh.py` (MediaPipe Face Detection) | 🔴 Cao | Người lạ hoặc một tấm ảnh trước camera cũng mở được cửa (xem mục 7) | Chỉ dùng làm mô hình; muốn dùng thật cần nhận diện danh tính + liveness + xác thực thứ hai (PIN/thẻ) |
| 2 | Lệnh Serial `'o'`/`'c'` không xác thực | Python/LabVIEW ⇄ firmware `Test_ToanBo`, `He_Thong_Cua_V3`… | 🔴 Cao | Ai cắm được cáp USB vào ESP32 (hoặc mở được cổng COM trên máy) gửi `o` là mở cửa | Đặt ESP32 và cáp trong hộp khoá; thêm mã xác thực/HMAC vào khung lệnh |
| 3 | Không có trạng thái an toàn khi mất điện/mất kết nối | firmware cửa chính, garage, cửa bí mật | 🟠 Trung bình | Mất nguồn giữa chừng → cửa dừng ở vị trí bất kỳ; không có cảnh báo về máy tính | Thêm cảm biến vị trí cửa, quy định trạng thái an toàn (fail-secure/fail-safe) và báo lỗi ngược về máy tính |
| 4 | Cảnh báo gas/cháy chỉ dựa trên ngưỡng ADC thô | `Test_ToanBo` (MQ-2 ngưỡng 1500) | 🟠 Trung bình | Báo động trễ hoặc báo sai; không phải thiết bị báo cháy đạt chuẩn | Dùng đầu báo khói/gas thương mại cho an toàn thật; mô hình chỉ để học |
| 5 | Cổng `COM3` viết cứng, MediaPipe ghim bản cũ | `python/…`, `python/requirements.txt` (`mediapipe==0.10.14`) | 🟡 Thấp | Mở nhầm thiết bị khác; bản MediaPipe cũ không còn được vá lỗi | Cho chọn cổng khi chạy; chuyển sang MediaPipe Tasks API |

### ✅ Checklist trước khi chạy

- [ ] Đây là **mô hình học tập** — không lắp vào cửa nhà thật.
- [ ] Sửa `SERIAL_PORT` đúng cổng ESP32.
- [ ] Tách nguồn servo/motor, có cầu chì; kiểm tra chân strapping GPIO12 trước khi cấp nguồn.

---
*Đồ án môn Thị giác máy tính – ESP32 · Python (OpenCV, MediaPipe) · LabVIEW (NI Vision Acquisition, VISA).*
