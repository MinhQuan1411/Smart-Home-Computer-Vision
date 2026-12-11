// ===================== CẤU HÌNH PHẦN CỨNG =====================
const int SERVO_PIN = 18;
const int LIMIT_OPEN_PIN = 19;
const int LIMIT_CLOSE_PIN = 21;

// ===================== PWM SERVO =====================
const int PWM_CHANNEL = 0;
const int PWM_FREQ = 50;   // 50Hz cho servo
const int PWM_RES = 10;    // 10-bit (0 - 1023)

// Duty cycle (cần tinh chỉnh theo servo thực tế)
const int SERVO_STOP    = 77;
const int SERVO_FORWARD = 40;
const int SERVO_REVERSE = 115;

// ===================== HÀM PWM =====================
void servoWrite(int duty) {
  ledcWrite(PWM_CHANNEL, duty);
}

// ===================== STOP SERVO =====================
void stop_servo() {
  servoWrite(SERVO_STOP);
  Serial.println("-> Servo STOP");
}

// ===================== RESET SERVO =====================
void reset_servo() {
  Serial.println("-> RESET servo...");
  servoWrite(SERVO_STOP);
  delay(500);
  Serial.println("-> RESET DONE");
}

// ===================== MỞ CỬA =====================
void open_door() {
  Serial.println("-> OPEN door...");

  if (digitalRead(LIMIT_OPEN_PIN) == LOW) {
    Serial.println("-> Đã mở sẵn");
    return;
  }

  unsigned long startTime = millis();

  while (digitalRead(LIMIT_OPEN_PIN) == HIGH) {
    servoWrite(SERVO_FORWARD);
    delay(20);

    // chống kẹt (timeout 10s)
    if (millis() - startTime > 10000) {
      Serial.println("-> ERROR: OPEN timeout");
      break;
    }
  }

  stop_servo();
  Serial.println("-> OPEN DONE");
}

// ===================== ĐÓNG CỬA =====================
void close_door() {
  Serial.println("-> CLOSE door...");

  if (digitalRead(LIMIT_CLOSE_PIN) == LOW) {
    Serial.println("-> Đã đóng sẵn");
    return;
  }

  unsigned long startTime = millis();

  while (digitalRead(LIMIT_CLOSE_PIN) == HIGH) {
    servoWrite(SERVO_REVERSE);
    delay(20);

    // chống kẹt (timeout 10s)
    if (millis() - startTime > 10000) {
      Serial.println("-> ERROR: CLOSE timeout");
      break;
    }
  }

  stop_servo();
  Serial.println("-> CLOSE DONE");
}

// ===================== SETUP =====================
void setup() {
  Serial.begin(115200);

  pinMode(LIMIT_OPEN_PIN, INPUT_PULLUP);
  pinMode(LIMIT_CLOSE_PIN, INPUT_PULLUP);

  // ===== PWM CHUẨN ESP32 CORE 2.0.17 =====
  ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(SERVO_PIN, PWM_CHANNEL);

  reset_servo();
  stop_servo();

  Serial.println("====================================");
  Serial.println("COMMAND:");
  Serial.println("m -> OPEN");
  Serial.println("d -> CLOSE");
  Serial.println("r -> RESET");
  Serial.println("s -> STOP");
  Serial.println("====================================");
}

// ===================== LOOP =====================
void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();

    if (cmd == '\n' || cmd == '\r') return;

    switch (cmd) {
      case 'm':
      case 'M':
        open_door();
        break;

      case 'd':
      case 'D':
        close_door();
        break;

      case 'r':
      case 'R':
        reset_servo();
        break;

      case 's':
      case 'S':
        stop_servo();
        break;

      default:
        Serial.println("Invalid command (m/d/r/s)");
        break;
    }
  }

  delay(50);
}