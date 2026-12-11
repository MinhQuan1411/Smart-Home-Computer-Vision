#include <Wire.h>

// =========================================================================
// KHU VỰC CẤU HÌNH THÔNG SỐ CHUẨN (GIỮ NGUYÊN HOÀN TOÀN)
// =========================================================================
const int PCF8574_ADDR = 0x20;              
const unsigned long READ_INTERVAL = 300;    // Chu kỳ quét hệ thống (ms)

// --- THÔNG SỐ CỬA NGƯỜI (SIÊU ÂM THAY THẾ) ---
const float PIR_OPEN_DISTANCE = 20.0;       // Vật cản cách cảm biến người DƯỚI 20cm thì tính là đang đứng chờ
const unsigned long PIR_REQUIRED_TIME = 10000; // Phải đứng duy trì dưới khoảng cách đó 10 giây liên tục

// --- THÔNG SỐ CỬA GARAGE (SIÊU ÂM) ---
const float GARAGE_OPEN_DISTANCE = 10.0;    // Xe phải đứng DƯỚI 10cm
const float GARAGE_CLOSE_DISTANCE = 30.0;   // Trên 30cm xem như trống trải
const unsigned long GARAGE_REQUIRED_TIME = 5000; // Xe phải đậu cố định liên tục 5 giây
// =========================================================================

#define I2C_SDA 15
#define I2C_SCL 22

// Định nghĩa 2 chân ECHO nhận xung tốc độ cao trên ESP32
#define PIR_ECHO_PIN 16    // Chân Echo cửa người (Nối vào G16)
#define GARAGE_ECHO_PIN 35 // Chân Echo cửa garage (Nối vào G35)

unsigned long lastReadTime = 0;

// Bộ đếm thời gian thực cho CỬA NGƯỜI
unsigned long pirMatchStartTime = 0; 
bool isPirTiming = false;

// Bộ đếm thời gian thực cho CỬA GARAGE
unsigned long garageMatchStartTime = 0;
bool isGarageTiming = false;
bool finalGarageState = false;

// HÀM KÍCH XUNG SIÊU ÂM ĐỘC LẬP - SỬA LỖI KHÔNG NHẬN CHÂN P0/P1
void triggerUltrasonic(byte pinBit) {
    // Bước 1: Đảm bảo chân TRIG ở mức LOW
    Wire.beginTransmission(PCF8574_ADDR);
    Wire.write(0x00); 
    Wire.endTransmission();
    delayMicroseconds(2);

    // Bước 2: Kích chân TRIG lên HIGH (Bật đúng bit của chân đó)
    Wire.beginTransmission(PCF8574_ADDR);
    Wire.write(pinBit); 
    Wire.endTransmission();
    delayMicroseconds(10); // Giữ xung 10 micro giây chuẩn kỹ thuật

    // Bước 3: Hạ chân TRIG về LOW để cảm biến phát sóng
    Wire.beginTransmission(PCF8574_ADDR);
    Wire.write(0x00); 
    Wire.endTransmission();
}

void setup() {
    Serial.begin(115200);
    Wire.begin(I2C_SDA, I2C_SCL); 
    
    // Khởi tạo PCF8574 dập tắt toàn bộ các chân về mức 0
    Wire.beginTransmission(PCF8574_ADDR);
    Wire.write(0x00);
    Wire.endTransmission();
    
    pinMode(PIR_ECHO_PIN, INPUT);
    pinMode(GARAGE_ECHO_PIN, INPUT);
    
    Serial.println("\n===== HE THONG KICH XUNG TACH BIET HOAN TOAN SAN SANG =====");
}

void loop() {
    if (millis() - lastReadTime >= READ_INTERVAL) {
        lastReadTime = millis();

        Serial.println("\n==============================================");
        Serial.println("--- [ HE THONG QUET TRANG THAI REAL-TIME ] ---");

        // =========================================================================
        // LOGIC 1: XỬ LÝ CỬA NGƯỜI (TRIG = P0 của PCF8574 ứng với bit số 1: 0x01)
        // =========================================================================
        triggerUltrasonic(0x01); // Gọi hàm kích riêng chân P0

        long pirDuration = pulseIn(PIR_ECHO_PIN, HIGH, 25000); 
        float pirDistance = (pirDuration / 2.0) / 29.1;

        if (pirDuration != 0 && pirDistance <= PIR_OPEN_DISTANCE) {
            Serial.print("[CỬA NGƯỜI]: Phát hiện vật cản gần: ");
            Serial.print(pirDistance);
            Serial.println(" cm");

            if (!isPirTiming) {
                pirMatchStartTime = millis();
                isPirTiming = true;
            }
            
            unsigned long elapsedPir = millis() - pirMatchStartTime;
            if (elapsedPir >= PIR_REQUIRED_TIME) {
                Serial.println("[CỬA NGƯỜI]: XÁC NHẬN CÓ NGƯỜI ĐỨNG QUÁ 10 GIÂY!");
            } else {
                Serial.print("   => [TIẾN TRÌNH CỬA NGƯỜI]: Duy trì được: ");
                Serial.print(elapsedPir / 1000.0);
                Serial.println("s / 10s.");
                Serial.println("[CỬA NGƯỜI]: Không có người.");
            }
        } 
        else {
            isPirTiming = false;
            Serial.println("[CỬA NGƯỜI]: Không có người.");
        }

        // Tạo khoảng trễ nhỏ để sóng siêu âm cửa 1 tan hết trong không khí, tránh dội nhầm sang cửa 2
        delay(30); 

        // =========================================================================
        // LOGIC 2: XỬ LÝ CỬA GARAGE (TRIG = P1 của PCF8574 ứng với bit số 2: 0x02)
        // =========================================================================
        triggerUltrasonic(0x02); // Gọi hàm kích riêng chân P1

        long garageDuration = pulseIn(GARAGE_ECHO_PIN, HIGH, 25000); 
        float garageDistance = (garageDuration / 2.0) / 29.1;

        if (garageDuration == 0 || garageDistance > GARAGE_OPEN_DISTANCE) {
            isGarageTiming = false;
            finalGarageState = false;
            
            if (garageDuration == 0) {
                Serial.println("[CỬA GARAGE]: Trống hoàn toàn hoặc lỗi cảm biến.");
            } else {
                Serial.print("[CỬA GARAGE]: Khoảng cách trống trải: ");
                Serial.print(garageDistance);
                Serial.println(" cm");
            }
        } 
        else {
            Serial.print("[CỬA GARAGE]: Phát hiện xe ở cự ly gần: ");
            Serial.print(garageDistance);
            Serial.println(" cm");

            if (!isGarageTiming) {
                garageMatchStartTime = millis();
                isGarageTiming = true;
            }

            unsigned long elapsedGarage = millis() - garageMatchStartTime;
            if (elapsedGarage >= GARAGE_REQUIRED_TIME) {
                finalGarageState = true; 
            } else {
                Serial.print("   => [TIẾN TRÌNH GARAGE]: Xe đỗ được: ");
                Serial.print(elapsedGarage / 1000.0);
                Serial.println("s / 5s.");
            }
        }

        if (finalGarageState) {
            Serial.println("[CỬA GARAGE]: XÁC NHẬN CÓ XE ĐẬU QUÁ 5S -> PHÁT LỆNH MỞ CỬA!");
        } else {
            Serial.println("[CỬA GARAGE]: Không báo có xe đỗ.");
        }
    }
}