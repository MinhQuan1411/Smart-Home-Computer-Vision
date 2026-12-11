// --- CẤU HÌNH PHẦN CỨNG ---
const int SERVO_PIN = 18;
const int LIMIT_OPEN_PIN = 19;
const int LIMIT_CLOSE_PIN = 21;

// --- CẤU HÌNH PWM CHO SERVO (ESP32 sử dụng ledc) ---
const int PWM_CHANNEL = 0;
const int PWM_FREQ = 50;       // Tần số 50Hz cho Servo
const int PWM_RES = 10;        // Độ phân giải 10-bit (giá trị từ 0 đến 1023)

// Giá trị duty cycle (Cân chỉnh tương đương 0-1023)
const int SERVO_STOP = 77;     // Dừng lại hoàn toàn (~1.5ms)
const int SERVO_FORWARD = 40;  // Quay tới / Mở (~1.0ms)
const int SERVO_REVERSE = 115; // Quay lùi / Đóng (~2.0ms)

void stop_servo() {
  ledcWrite(SERVO_PIN, SERVO_STOP);
  Serial.println("-> Servo ĐÃ DỪNG.");
}

void open_door() {
  Serial.println("-> Đang xoay để MỞ...");
  if (digitalRead(LIMIT_OPEN_PIN) == LOW) {
    Serial.println("-> Cửa đã mở sẵn từ trước rồi!");
    return;
  }

  while (digitalRead(LIMIT_OPEN_PIN) == HIGH) {
    ledcWrite(SERVO_PIN, SERVO_FORWARD);
    delay(50);
  }
  stop_servo();
  Serial.println("-> ĐÃ MỞ XONG (Chạm giới hạn)!");
}

void close_door() {
  Serial.println("-> Đang xoay để ĐÓNG...");
  if (digitalRead(LIMIT_CLOSE_PIN) == LOW) {
    Serial.println("-> Cửa đã đóng sẵn từ trước rồi!");
    return;
  }

  while (digitalRead(LIMIT_CLOSE_PIN) == HIGH) {
    ledcWrite(SERVO_PIN, SERVO_REVERSE);
    delay(50);
  }
  stop_servo();
  Serial.println("-> ĐÃ ĐÓNG XONG (Chạm giới hạn)!");
}

void setup() {
  Serial.begin(115200);
  
  // Cấu hình các chân công tắc giới hạn (Kéo lên nguồn, chạm là LOW)
  pinMode(LIMIT_OPEN_PIN, INPUT_PULLUP);
  pinMode(LIMIT_CLOSE_PIN, INPUT_PULLUP);

  // Cấu hình PWM cho ESP32 chân 18 (Cú pháp cho ESP32 core bản mới 3.x)
  ledcAttach(SERVO_PIN, PWM_FREQ, PWM_RES);
  
  stop_servo(); // Ban đầu cho servo đứng yên
  
  Serial.println("========================================");
  Serial.println("HỆ THỐNG ĐIỀU KHIỂN QUA ARDUINO SERIAL MONITOR");
  Serial.println("Gõ 'm' + Enter để MỞ");
  Serial.println("Gõ 'd' + Enter để ĐÓNG");
  Serial.println("========================================");
}

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();
    
    // Bỏ qua các ký tự xuống dòng thừa (\n hoặc \r)
    if (command == '\n' || command == '\r') return;

    if (command == 'm' || command == 'M') {
      open_door();
    } else if (command == 'd' || command == 'D') {
      close_door();
    } else {
      Serial.println("Lệnh không hợp lệ! Vui lòng chỉ gõ 'm' hoặc 'd'.");
    }
  }
  delay(100);
}