/*
=============================================================================
  SMART HOME - ESP32 FIRMWARE
  Giao tiếp với LabVIEW qua UART (Serial) - Baud 9600
  ESP32 Arduino Core v2.0.17
=============================================================================

  LỆNH NHẬN TỪ LABVIEW (LabVIEW gửi qua VISA Write):
  ┌──────────────────┬────────────────────────────────────┐
  │ Lệnh             │ Chức năng                          │
  ├──────────────────┼────────────────────────────────────┤
  │ OPEN_DOOR        │ Mở cửa (servo quay thuận)          │
  │ CLOSE_DOOR       │ Đóng cửa (servo quay ngược)        │
  │ STOP_DOOR        │ Dừng cửa (servo dừng)              │
  │ FAN_BED_ON       │ Bật quạt phòng ngủ                 │
  │ FAN_BED_OFF      │ Tắt quạt phòng ngủ                 │
  │ FAN_LIVING_ON    │ Bật quạt phòng khách               │
  │ FAN_LIVING_OFF   │ Tắt quạt phòng khách               │
  └──────────────────┴────────────────────────────────────┘

  DỮ LIỆU GỬI VỀ LABVIEW (định dạng CSV, mỗi 500ms):
    TEMP,HUM,GAS,FIRE,GAS_ALARM
    Ví dụ: "28.5,65.2,120,0,0\n"
    
    Các trường:
      TEMP      - Nhiệt độ (°C, float)
      HUM       - Độ ẩm (%, float)
      GAS       - Giá trị cảm biến gas (0-4095, int)
      FIRE      - Báo cháy (0/1)
      GAS_ALARM - Báo gas (0/1)

  PIN:
    DHT22           → GPIO 4
    MQ-2 (analog)   → GPIO 34
    Cảm biến lửa    → GPIO 35 (LOW = có lửa)
    Relay quạt ngủ  → GPIO 26
    Relay quạt khách → GPIO 27
    Servo cửa       → GPIO 18

=============================================================================
*/

#include <Arduino.h>
#include <DHT.h>
#include <ESP32Servo.h>

// ─────────────────────────────────────────────
// PIN CONFIGURATION
// ─────────────────────────────────────────────
#define DHT_PIN         4       // DHT22 data pin
#define DHT_TYPE        DHT22

#define GAS_PIN         34      // MQ-2 analog (ADC1)
#define FIRE_PIN        35      // Cảm biến lửa (digital, LOW = có lửa)

#define RELAY_FAN_BED   26      // Relay quạt phòng ngủ  (LOW = BẬT với relay thường)
#define RELAY_FAN_LIVING 27     // Relay quạt phòng khách

#define SERVO_PIN       18      // Servo điều khiển cửa

// ─────────────────────────────────────────────
// NGƯỠNG CẢNH BÁO
// ─────────────────────────────────────────────
#define GAS_THRESHOLD   1500    // ADC raw, vượt ngưỡng → báo gas (0-4095)
#define SEND_INTERVAL   500     // ms - chu kỳ gửi dữ liệu về LabVIEW

// ─────────────────────────────────────────────
// GÓC SERVO
// ─────────────────────────────────────────────
#define SERVO_OPEN_ANGLE   90   // Góc khi mở cửa
#define SERVO_CLOSE_ANGLE  0    // Góc khi đóng cửa
#define SERVO_STOP_ANGLE   45   // Góc dừng (giữa chừng)

// ─────────────────────────────────────────────
// OBJECTS
// ─────────────────────────────────────────────
DHT dht(DHT_PIN, DHT_TYPE);
Servo doorServo;

// ─────────────────────────────────────────────
// BIẾN TRẠNG THÁI
// ─────────────────────────────────────────────
unsigned long lastSendTime = 0;
String inputBuffer = "";

// ─────────────────────────────────────────────
// SETUP
// ─────────────────────────────────────────────
void setup() {
  // Serial giao tiếp LabVIEW
  Serial.begin(9600);
  Serial.setTimeout(100);

  // DHT
  dht.begin();

  // Cảm biến lửa
  pinMode(FIRE_PIN, INPUT_PULLUP);  // LOW = có lửa

  // Relay (active LOW - relay thường dùng active low)
  pinMode(RELAY_FAN_BED, OUTPUT);
  pinMode(RELAY_FAN_LIVING, OUTPUT);
  digitalWrite(RELAY_FAN_BED, HIGH);     // Tắt relay (active LOW)
  digitalWrite(RELAY_FAN_LIVING, HIGH);  // Tắt relay

  // Servo
  doorServo.attach(SERVO_PIN);
  doorServo.write(SERVO_CLOSE_ANGLE);    // Đóng cửa khi khởi động
  delay(500);

  // Thông báo sẵn sàng
  Serial.println("ESP32_READY");
}

// ─────────────────────────────────────────────
// LOOP
// ─────────────────────────────────────────────
void loop() {

  // ── 1. Đọc lệnh từ LabVIEW ──────────────────
  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == '\n' || c == '\r') {
      if (inputBuffer.length() > 0) {
        inputBuffer.trim();
        processCommand(inputBuffer);
        inputBuffer = "";
      }
    } else {
      inputBuffer += c;
      // Bảo vệ buffer overflow
      if (inputBuffer.length() > 64) {
        inputBuffer = "";
      }
    }
  }

  // ── 2. Gửi dữ liệu cảm biến định kỳ ────────
  unsigned long now = millis();
  if (now - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = now;
    sendSensorData();
  }
}

// ─────────────────────────────────────────────
// XỬ LÝ LỆNH TỪ LABVIEW
// ─────────────────────────────────────────────
void processCommand(String cmd) {
  cmd.toUpperCase();
  cmd.trim();

  if (cmd == "OPEN_DOOR") {
    doorServo.write(SERVO_OPEN_ANGLE);

  } else if (cmd == "CLOSE_DOOR") {
    doorServo.write(SERVO_CLOSE_ANGLE);

  } else if (cmd == "STOP_DOOR") {
    // Giữ nguyên vị trí hiện tại (ghi lại góc hiện tại)
    int currentAngle = doorServo.read();
    doorServo.write(currentAngle);

  } else if (cmd == "FAN_BED_ON") {
    digitalWrite(RELAY_FAN_BED, LOW);   // Bật (active LOW)

  } else if (cmd == "FAN_BED_OFF") {
    digitalWrite(RELAY_FAN_BED, HIGH);  // Tắt

  } else if (cmd == "FAN_LIVING_ON") {
    digitalWrite(RELAY_FAN_LIVING, LOW);

  } else if (cmd == "FAN_LIVING_OFF") {
    digitalWrite(RELAY_FAN_LIVING, HIGH);

  }
  // Các lệnh không nhận dạng được → bỏ qua
}

// ─────────────────────────────────────────────
// GỬI DỮ LIỆU CẢM BIẾN VỀ LABVIEW
// Format: "TEMP,HUM,GAS,FIRE,GAS_ALARM\n"
// ─────────────────────────────────────────────
void sendSensorData() {
  // Đọc DHT22
  float temperature = dht.readTemperature();
  float humidity    = dht.readHumidity();

  // Xử lý lỗi DHT (NaN)
  if (isnan(temperature)) temperature = -1.0;
  if (isnan(humidity))    humidity    = -1.0;

  // Đọc MQ-2
  int gasRaw = analogRead(GAS_PIN);

  // Đọc cảm biến lửa (LOW = có lửa)
  int fireRaw  = digitalRead(FIRE_PIN);
  int fireAlarm = (fireRaw == LOW) ? 1 : 0;

  // Ngưỡng gas
  int gasAlarm = (gasRaw > GAS_THRESHOLD) ? 1 : 0;

  // Gửi CSV
  Serial.print(temperature, 1);
  Serial.print(",");
  Serial.print(humidity, 1);
  Serial.print(",");
  Serial.print(gasRaw);
  Serial.print(",");
  Serial.print(fireAlarm);
  Serial.print(",");
  Serial.println(gasAlarm);
}
