// ============================================================================================================================
//  HỆ THỐNG CỬA THÔNG MINH - ESP32 (ĐÃ FIX LỖI NHIỄU CẢM BIẾN & DELAY BLOCKING)
//  Phiên bản: V3.1 - Sửa lỗi thuật toán lọc nhiễu siêu âm + Chạy đa nhiệm không chặn delay()
// ============================================================================================================================

#include <Wire.h>
#include <ESP32Servo.h>

// ============================================================================================================================
//  PHẦN 2: ĐỊNH NGHĨA GPIO (GIỮ NGUYÊN)
// ============================================================================================================================
#define I2C_SDA_PIN          15
#define I2C_SCL_PIN          22
const int PCF8574_ADDR     = 0x20;

#define ECHO_GARAGE          35    
#define ECHO_MAIN_DOOR       16    

#define GARAGE_IN3           14    
#define GARAGE_IN4           27    
#define GARAGE_ENB           12    

#define MAIN_DOOR_SERVO_PIN  26    

// ============================================================================================================================
//  PHẦN 3: PHÂN BỔ KÊNH PWM (GIỮ NGUYÊN)
// ============================================================================================================================
const int GARAGE_PWM_CH    = 0;
const int GARAGE_PWM_FREQ  = 5000;
const int GARAGE_PWM_RES   = 8;

// ============================================================================================================================
//  PHẦN 4: THÔNG SỐ CẢM BIẾN SIÊU ÂM (GIỮ NGUYÊN)
// ============================================================================================================================
const unsigned long SENSOR_INTERVAL        = 300;    

// --- Cửa Garage ---
const float    GARAGE_DETECT_DIST          = 10.0;   
const unsigned long GARAGE_OPEN_HOLD_MS    = 10000;  
const unsigned long GARAGE_CLOSE_DELAY_MS  = 10000;  

// --- Cửa chính ---
const float    MAIN_DETECT_DIST            = 20.0;   
const unsigned long MAIN_OPEN_HOLD_MS      = 10000;  
const unsigned long MAIN_CLOSE_DELAY_MS    = 10000;  

// ============================================================================================================================
//  PHẦN 5: THÔNG SỐ MOTOR CỬA GARAGE (GIỮ NGUYÊN)
// ============================================================================================================================
int garageOpenSpeed   = 255;   
int garageOpenTime    = 900;   
int garageCloseSpeed  = 180;   
int garageCloseTime   = 800;   

// Biến quản lý chạy motor không chặn (Non-blocking)
unsigned long garageMotorStartTime = 0;
bool isGarageMotorRunning = false;
int  garageMotorCurrentDir = 0; // 0: Dừng, 1: Mở, 2: Đóng

// ============================================================================================================================
//  PHẦN 6: THÔNG SỐ SERVO CỬA CHÍNH (GIỮ NGUYÊN)
// ============================================================================================================================
const int MAIN_CLOSE_ANGLE   = 38;    
const int MAIN_OPEN_ANGLE    = 135;   
const int MAIN_SMOOTH_DELAY  = 20;    

Servo mainDoorServo;
int   mainCurrentAngle = MAIN_CLOSE_ANGLE;  

// Biến quản lý Servo quay mượt không chặn
unsigned long lastServoStepTime = 0;
int   mainTargetAngle = MAIN_CLOSE_ANGLE;

// ============================================================================================================================
//  PHẦN 7: BIẾN TRẠNG THÁI CỬA (GIỮ NGUYÊN)
// ============================================================================================================================
enum DoorState {
    CLOSED,
    WAITING_OPEN,
    OPEN,
    WAITING_CLOSE
};

DoorState     garageState          = CLOSED;
unsigned long garageStateStartTime = 0;    

DoorState     mainState            = CLOSED;
unsigned long mainStateStartTime   = 0;    

unsigned long lastSensorTime       = 0;

// ============================================================================================================================
//  PHẦN 8: PROTOTYPE HÀM
// ============================================================================================================================
void triggerUltrasonic(byte pinBit);
float readStableDistance(int echoPin, byte pcfBit);
void startGarageMotor(int direction, int speed);
void updateGarageMotorTimeout();
void garageStopMotor();
void updateServoSmooth();
void mainDoorOpen();
void mainDoorClose();
const char* stateToStr(DoorState s);
void processGarageLogic(float dist);
void processMainDoorLogic(float dist);

// ============================================================================================================================
//  PHẦN 9: SETUP
// ============================================================================================================================
void setup() {
    Serial.begin(115200);
    delay(500); 

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.beginTransmission(PCF8574_ADDR);
    Wire.write(0x00);  
    Wire.endTransmission();

    pinMode(ECHO_GARAGE,    INPUT);
    pinMode(ECHO_MAIN_DOOR, INPUT);

    pinMode(GARAGE_IN3, OUTPUT);
    pinMode(GARAGE_IN4, OUTPUT);
    ledcSetup(GARAGE_PWM_CH, GARAGE_PWM_FREQ, GARAGE_PWM_RES);
    ledcAttachPin(GARAGE_ENB, GARAGE_PWM_CH);
    garageStopMotor();  

    mainDoorServo.setPeriodHertz(50);
    mainDoorServo.attach(MAIN_DOOR_SERVO_PIN, 500, 2400);
    mainDoorServo.write(MAIN_CLOSE_ANGLE);  

    while (Serial.available() > 0) { Serial.read(); }

    Serial.println("\n=================================================================");
    Serial.println(" HE THONG CUA THONG MINH V3.1 - DA FIX LOI NHIEU CAM BIEN SAN SANG");
    Serial.println("=================================================================");
}

// ============================================================================================================================
//  PHẦN 10: LOOP CHÍNH
// ============================================================================================================================
void loop() {
    // Luôn cập nhật trạng thái ngắt động cơ và di chuyển servo mượt tự động (Không chặn)
    updateGarageMotorTimeout();
    updateServoSmooth();

    // ── 10A. XỬ LÝ LỆNH SERIAL THỦ CÔNG ───────────────────────────────────────
    if (Serial.available() > 0) {
        char cmd = (char)Serial.read();

        switch (cmd) {
            case 'g': case 'G':
                Serial.println("\n[THU CONG] Lenh MO cua Garage...");
                startGarageMotor(1, garageOpenSpeed); // Hướng 1 = Mở
                garageState = OPEN;              
                garageStateStartTime = millis(); 
                break;

            case 'h': case 'H':
                Serial.println("\n[THU CONG] Lenh DONG cua Garage...");
                startGarageMotor(2, garageCloseSpeed); // Hướng 2 = Đóng
                garageState = CLOSED;            
                break;

            case 'o': case 'O':
                Serial.println("\n[THU CONG] Lenh MO cua Chinh...");
                mainDoorOpen();
                mainState = OPEN;                
                mainStateStartTime = millis();   
                break;

            case 'c': case 'C':
                Serial.println("\n[THU CONG] Lenh DONG cua Chinh...");
                mainDoorClose();
                mainState = CLOSED;              
                break;
        }
        while (Serial.available() > 0) { Serial.read(); }
    }

    // ── 10B. QUÉT CẢM BIẾN SIÊU ÂM ĐỊNH KỲ (LỌC NHIỄU TRUNG VỊ 3 LẦN) ───────────
    if (millis() - lastSensorTime >= SENSOR_INTERVAL) {
        lastSensorTime = millis();

        // Đọc khoảng cách Garage ổn định (mã bit PCF: 0x01)
        float garageDist = readStableDistance(ECHO_GARAGE, 0x01);
        
        // Trễ nhỏ không chặn để tách sóng giữa 2 cảm biến
        delayMicroseconds(500); 
        
        // Đọc khoảng cách Cửa chính ổn định (mã bit PCF: 0x02)
        float mainDist = readStableDistance(ECHO_MAIN_DOOR, 0x02);

        // In trạng thái ra Serial Monitor
        Serial.println("\n─────────────────────────────────────────────");
        Serial.print("[GARAGE  ] Khoang cach: ");
        if (garageDist > 500) { Serial.print("Trong/Loi ("); Serial.print(garageDist); Serial.print("cm) | "); }
        else { Serial.print(garageDist, 1); Serial.print(" cm  |  Trang thai: "); }
        Serial.println(stateToStr(garageState));

        Serial.print("[CUA CHINH] Khoang cach: ");
        if (mainDist > 500) { Serial.print("Trong/Loi ("); Serial.print(mainDist); Serial.print("cm) | "); }
        else { Serial.print(mainDist, 1); Serial.print(" cm  |  Trang thai: "); }
        Serial.println(stateToStr(mainState));

        // Xử lý logic tự động không bị ảnh hưởng bởi delay tải nặng
        processGarageLogic(garageDist);
        processMainDoorLogic(mainDist);
    }
}

// ============================================================================================================================
//  PHẦN 11 & 12: LOGIC TỰ ĐỘNG (GIỮ NGUYÊN HOÀN TOÀN LOGIC CỦA BẠN)
// ============================================================================================================================
void processGarageLogic(float dist) {
    bool carNearby = (dist >= 0 && dist < GARAGE_DETECT_DIST);

    switch (garageState) {
        case CLOSED:
            if (carNearby) {
                garageState          = WAITING_OPEN;
                garageStateStartTime = millis();
                Serial.println("[GARAGE  ] >> Phat hien xe! Bat dau dem 10s de mo cua...");
            }
            break;
        case WAITING_OPEN:
            if (carNearby) {
                unsigned long elapsed = millis() - garageStateStartTime;
                Serial.print("[GARAGE  ] >> Xe dung duoc: "); Serial.print(elapsed / 1000.0, 1); Serial.println("s / 10s");
                if (elapsed >= GARAGE_OPEN_HOLD_MS) {
                    Serial.println("[GARAGE  ] >> XAC NHAN! Mo cua tu dong...");
                    startGarageMotor(1, garageOpenSpeed);
                    garageState          = OPEN;
                    garageStateStartTime = millis();
                }
            } else {
                garageState = CLOSED;
                Serial.println("[GARAGE  ] >> Xe roi di truoc 10s. Reset.");
            }
            break;
        case OPEN:
            if (!carNearby) {
                garageState          = WAITING_CLOSE;
                garageStateStartTime = millis();
                Serial.println("[GARAGE  ] >> Xe da roi! Bat dau dem 10s de dong cua...");
            }
            break;
        case WAITING_CLOSE:
            if (!carNearby) {
                unsigned long elapsed = millis() - garageStateStartTime;
                Serial.print("[GARAGE  ] >> Cho dong: "); Serial.print(elapsed / 1000.0, 1); Serial.println("s / 10s");
                if (elapsed >= GARAGE_CLOSE_DELAY_MS) {
                    Serial.println("[GARAGE  ] >> DONG cua tu dong...");
                    startGarageMotor(2, garageCloseSpeed);
                    garageState = CLOSED;
                }
            } else {
                garageState          = OPEN;
                garageStateStartTime = millis();
                Serial.println("[GARAGE  ] >> Xe quay lai! Huy dong cua, giu mo.");
            }
            break;
    }
}

void processMainDoorLogic(float dist) {
    bool personNearby = (dist >= 0 && dist < MAIN_DETECT_DIST);

    switch (mainState) {
        case CLOSED:
            if (personNearby) {
                mainState          = WAITING_OPEN;
                mainStateStartTime = millis();
                Serial.println("[CUA CHINH] >> Phat hien nguoi! Bat dau dem 10s de mo cua...");
            }
            break;
        case WAITING_OPEN:
            if (personNearby) {
                unsigned long elapsed = millis() - mainStateStartTime;
                Serial.print("[CUA CHINH] >> Nguoi dung duoc: "); Serial.print(elapsed / 1000.0, 1); Serial.println("s / 10s");
                if (elapsed >= MAIN_OPEN_HOLD_MS) {
                    Serial.println("[CUA CHINH] >> XAC NHAN! Mo cua tu dong...");
                    mainDoorOpen();
                    mainState          = OPEN;
                    mainStateStartTime = millis();
                }
            } else {
                mainState = CLOSED;
                Serial.println("[CUA CHINH] >> Nguoi roi di truoc 10s. Reset.");
            }
            break;
        case OPEN:
            if (!personNearby) {
                mainState          = WAITING_CLOSE;
                mainStateStartTime = millis();
                Serial.println("[CUA CHINH] >> Nguoi da roi! Bat dau dem 10s de dong cua...");
            }
            break;
        case WAITING_CLOSE:
            if (!personNearby) {
                unsigned long elapsed = millis() - mainStateStartTime;
                Serial.print("[CUA CHINH] >> Cho dong: "); Serial.print(elapsed / 1000.0, 1); Serial.println("s / 10s");
                if (elapsed >= MAIN_CLOSE_DELAY_MS) {
                    Serial.println("[CUA CHINH] >> DONG cua tu dong...");
                    mainDoorClose();
                    mainState = CLOSED;
                }
            } else {
                mainState          = OPEN;
                mainStateStartTime = millis();
                Serial.println("[CUA CHINH] >> Nguoi quay lai! Huy dong cua, giu mo.");
            }
            break;
    }
}

// ============================================================================================================================
//  PHẦN 13: BỘ LỌC PHẦN MỀM CHỐNG NHIỄU SIÊU ÂM TRUNG VỊ (ĐÃ FIX LỖI NHẢY ẢO)
// ============================================================================================================================
void triggerUltrasonic(byte pinBit) {
    Wire.beginTransmission(PCF8574_ADDR);
    Wire.write(0x00); Wire.endTransmission();
    delayMicroseconds(2);
    Wire.beginTransmission(PCF8574_ADDR);
    Wire.write(pinBit); Wire.endTransmission();
    delayMicroseconds(10);
    Wire.beginTransmission(PCF8574_ADDR);
    Wire.write(0x00); Wire.endTransmission();
}

float readStableDistance(int echoPin, byte pcfBit) {
    long duration; float d1, d2, d3;

    // Đo lần 1
    triggerUltrasonic(pcfBit); duration = pulseIn(echoPin, HIGH, 25000);
    d1 = (duration == 0) ? 999.0 : (duration / 2.0) / 29.1; delayMicroseconds(600);

    // Đo lần 2
    triggerUltrasonic(pcfBit); duration = pulseIn(echoPin, HIGH, 25000);
    d2 = (duration == 0) ? 999.0 : (duration / 2.0) / 29.1; delayMicroseconds(600);

    // Đo lần 3
    triggerUltrasonic(pcfBit); duration = pulseIn(echoPin, HIGH, 25000);
    d3 = (duration == 0) ? 999.0 : (duration / 2.0) / 29.1;

    // Thuật toán tìm số ở giữa (Median Filter) để triệt tiêu đỉnh nhiễu đột biến
    if ((d1 <= d2 && d2 <= d3) || (d3 <= d2 && d2 <= d1)) return d2;
    if ((d2 <= d1 && d1 <= d3) || (d3 <= d1 && d1 <= d2)) return d1;
    return d3;
}

// ============================================================================================================================
//  PHẦN 14: ĐIỀU KHIỂN MOTOR CỬA GARAGE KHÔNG CHẶN (NON-BLOCKING)
// ============================================================================================================================
void startGarageMotor(int direction, int speed) {
    garageMotorStartTime = millis();
    isGarageMotorRunning = true;
    garageMotorCurrentDir = direction;

    if (direction == 1) { // Quay tiến (MỞ)
        digitalWrite(GARAGE_IN3, HIGH);
        digitalWrite(GARAGE_IN4, LOW);
        ledcWrite(GARAGE_PWM_CH, speed);
        Serial.println("[GARAGE  ] -> Dang KICH HOAT MOTOR MO...");
    } else if (direction == 2) { // Quay ngược (ĐÓNG)
        digitalWrite(GARAGE_IN3, LOW);
        digitalWrite(GARAGE_IN4, HIGH);
        ledcWrite(GARAGE_PWM_CH, speed);
        Serial.println("[GARAGE  ] -> Dang KICH HOAT MOTOR DONG...");
    }
}

void updateGarageMotorTimeout() {
    if (!isGarageMotorRunning) return;
    
    unsigned long currentTimeout = (garageMotorCurrentDir == 1) ? garageOpenTime : garageCloseTime;
    if (millis() - garageMotorStartTime >= currentTimeout) {
        garageStopMotor();
        Serial.println("[GARAGE  ] -> [OK] Hoan thanh chu ky motor.");
    }
}

void garageStopMotor() {
    digitalWrite(GARAGE_IN3, LOW);
    digitalWrite(GARAGE_IN4, LOW);
    ledcWrite(GARAGE_PWM_CH, 0);
    isGarageMotorRunning = false;
    garageMotorCurrentDir = 0;
}

// ============================================================================================================================
//  PHẦN 15: ĐIỀU KHIỂN SERVO CỬA CHÍNH KHÔNG CHẶN (NON-BLOCKING)
// ============================================================================================================================
void updateServoSmooth() {
    if (mainCurrentAngle == mainTargetAngle) return;

    if (millis() - lastServoStepTime >= MAIN_SMOOTH_DELAY) {
        lastServoStepTime = millis();
        
        if (mainCurrentAngle < mainTargetAngle) {
            mainCurrentAngle++;
        } else {
            mainCurrentAngle--;
        }
        mainDoorServo.write(mainCurrentAngle);

        if (mainCurrentAngle == mainTargetAngle) {
            Serial.print("[CUA CHINH] Cua da den vi tri dat: ");
            Serial.print(mainCurrentAngle); Serial.println("°");
        }
    }
}

void mainDoorOpen() {
    Serial.println("[CUA CHINH] -> Dat muc tieu: MO CUA");
    mainTargetAngle = MAIN_OPEN_ANGLE;
}

void mainDoorClose() {
    Serial.println("[CUA CHINH] -> Dat muc tieu: DONG CUA");
    mainTargetAngle = MAIN_CLOSE_ANGLE;
}

// ============================================================================================================================
//  PHẦN 16: HÀM TIỆN ÍCH (GIỮ NGUYÊN)
// ============================================================================================================================
const char* stateToStr(DoorState s) {
    switch (s) {
        case CLOSED:        return "DONG";
        case WAITING_OPEN:  return "CHO MO...";
        case OPEN:          return "MO";
        case WAITING_CLOSE: return "CHO DONG...";
        default:            return "???";
    }
}