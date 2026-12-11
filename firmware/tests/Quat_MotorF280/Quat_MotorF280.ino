#define IN1 23  // Chân G23
#define IN2 17  // Chân G17
#define ENA 5   // Chân G5 (PWM điều khiển tốc độ)

// Định nghĩa 5 cấp độ tốc độ (giá trị PWM từ 0 - 255)
const int SPEED_LEVELS[6] = {0, 51, 102, 153, 204, 255}; 

int currentLevel = 3;    // Mặc định khởi động ở cấp độ 3
bool isRunning = false;  // Mặc định ban đầu động cơ DỪNG

// Hàm cập nhật trạng thái thực tế của Motor
void updateMotor() {
    if (isRunning) {
        // Khóa cứng chiều quay số 2 (IN1 = LOW, IN2 = HIGH)
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, HIGH);
        
        // Xuất xung PWM theo cấp độ hiện tại
        int pwmValue = SPEED_LEVELS[currentLevel];
        analogWrite(ENA, pwmValue);
        
        Serial.print("--> MOTOR: DANG CHAY | Cap do: ");
        Serial.print(currentLevel);
        Serial.print(" (PWM: ");
        Serial.print(pwmValue);
        Serial.println(")");
    } else {
        // Dừng động cơ hoàn toàn
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, LOW);
        analogWrite(ENA, 0);
        
        Serial.print("--> MOTOR: DANG DUNG | (Cap do cho: ");
        Serial.print(currentLevel);
        Serial.println(")");
    }
}

void setup() {
    Serial.begin(115200);

    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(ENA, OUTPUT);

    // Khởi tạo trạng thái ban đầu
    updateMotor();

    Serial.println("\n===== HE THONG DIEU KHIEN MOTOR F280 V1.0 =====");
    Serial.println("m = Cho dong co CHAY (On)");
    Serial.println("d = Cho dong co DUNG (Off)");
    Serial.println("1, 2, 3, 4, 5 = Thay doi cap do quay (Tu cham den nhanh nhat)");
    Serial.println("===============================================");
}

void loop() {
    if (Serial.available()) {
        char cmd = Serial.read();

        // Bỏ qua ký tự xuống dòng (Newline / Carriage Return)
        if (cmd == '\n' || cmd == '\r') return;

        // Xử lý lệnh kích hoạt trạng thái Chạy/Dừng
        if (cmd == 'm' || cmd == 'M') {
            isRunning = true;
            updateMotor();
        } 
        else if (cmd == 'd' || cmd == 'D') {
            isRunning = false;
            updateMotor();
        }
        // Xử lý lệnh thay đổi cấp độ (từ '1' đến '5')
        else if (cmd >= '1' && cmd <= '5') {
            // Chuyển đổi ký tự char sang số nguyên int (ví dụ: '3' - '0' = 3)
            currentLevel = cmd - '0'; 
            updateMotor();
        } 
        // Cảnh báo nếu nhập sai tập lệnh
        else {
            Serial.print("Lenh khong hop le: ");
            Serial.println(cmd);
        }
    }
}