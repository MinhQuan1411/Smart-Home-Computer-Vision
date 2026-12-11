#define IN1 23  // Chân điều khiển hướng 1 (G23)
#define IN2 17  // Chân điều khiển hướng 2 (G17)
#define ENA 5   // Chân điều khiển tốc độ PWM (G5)

int motorSpeed = 150; // Tốc độ ban đầu (0 - 255)
char currentDir = '0'; // Lưu trạng thái hướng hiện tại ('0': dừng, '1': thuận, '2': ngược)

// Hàm cập nhật trạng thái động cơ dựa trên hướng và tốc độ
void updateMotor() {
    if (currentDir == '1') {
        digitalWrite(IN1, HIGH);
        digitalWrite(IN2, LOW);
        analogWrite(ENA, motorSpeed);
        Serial.print("--> FORWARD | Speed: ");
    } 
    else if (currentDir == '2') {
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, HIGH);
        analogWrite(ENA, motorSpeed);
        Serial.print("--> REVERSE | Speed: ");
    } 
    else {
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, LOW);
        analogWrite(ENA, 0); // Tốc độ bằng 0 khi dừng
        Serial.print("--> STOP | Speed: ");
    }
    Serial.println(motorSpeed);
}

void setup()
{
    Serial.begin(115200);

    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(ENA, OUTPUT);

    // Khởi tạo ban đầu cho motor dừng
    updateMotor();

    Serial.println("===== MOTOR F280 & L298N WITH PWM TEST =====");
    Serial.println("1 = Quay thuan (FORWARD)");
    Serial.println("2 = Quay nguoc (REVERSE)");
    Serial.println("0 = Dung (STOP)");
    Serial.println("+ = Tang toc do (+25)");
    Serial.println("- = Giam toc do (-25)");
}

void loop()
{
    if (Serial.available())
    {
        char cmd = Serial.read();

        // Bỏ qua ký tự xuống dòng
        if (cmd == '\n' || cmd == '\r') return; 

        switch(cmd)
        {
            case '1':
                currentDir = '1';
                updateMotor();
                break;

            case '2':
                currentDir = '2';
                updateMotor();
                break;

            case '0':
                currentDir = '0';
                updateMotor();
                break;

            case '+':
                motorSpeed += 25;
                if (motorSpeed > 255) motorSpeed = 255; // Giới hạn tốc độ tối đa là 255
                updateMotor();
                break;

            case '-':
                motorSpeed -= 25;
                if (motorSpeed < 0) motorSpeed = 0; // Giới hạn tốc độ tối thiểu là 0
                updateMotor();
                break;
                
            default:
                Serial.print("Lenh khong hop le: ");
                Serial.println(cmd);
                break;
        }
    }
}