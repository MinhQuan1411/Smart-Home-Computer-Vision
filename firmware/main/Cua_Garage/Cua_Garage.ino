#include <Arduino.h>

//==================================================
// L298N
//==================================================
const int IN3_PIN = 14;
const int IN4_PIN = 27;
const int ENB_PIN = 12;

//==================================================
// PWM ESP32
//==================================================
const int PWM_CHANNEL = 0;
const int PWM_FREQ = 5000;
const int PWM_RESOLUTION = 8;

//==================================================
// THÔNG SỐ MOTOR
//==================================================
const int OPEN_SPEED  = 130;
const int CLOSE_SPEED = 100;

const unsigned long OPEN_TIME_MS  = 400;
const unsigned long CLOSE_TIME_MS = 400;

//==================================================
// THỜI GIAN GIỮ CỬA MỞ
//==================================================
const unsigned long HOLD_OPEN_MS = 15000;

//==================================================
// STATE MACHINE
//==================================================
enum GarageState
{
    GARAGE_CLOSED,
    GARAGE_OPENING,
    GARAGE_OPEN,
    GARAGE_CLOSING
};

GarageState garageState = GARAGE_CLOSED;

//==================================================
// BIẾN THỜI GIAN
//==================================================
unsigned long motorStartTime = 0;
unsigned long doorOpenedTime = 0;

//==================================================
// PROTOTYPE
//==================================================
void stopMotor();
void startOpen();
void startClose();
void updateStateMachine();
void printStatus();

//==================================================
// SETUP
//==================================================
void setup()
{
    Serial.begin(115200);

    pinMode(IN3_PIN, OUTPUT);
    pinMode(IN4_PIN, OUTPUT);

    ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
    ledcAttachPin(ENB_PIN, PWM_CHANNEL);

    //--------------------------------------------------
    // KHỞI ĐỘNG: TỰ ĐỘNG ĐÓNG CỬA ĐỂ ĐỒNG BỘ TRẠNG THÁI
    //--------------------------------------------------
    Serial.println("\n[SYSTEM] INITIALIZING...");
    Serial.println("[SYSTEM] HOMING: FORCING GARAGE DOOR TO CLOSE...");
    
    startClose(); // Kích hoạt quay motor theo chiều đóng
    
    // Chờ motor quay đủ thời gian đóng cửa (Block tạm thời chỉ khi khởi động)
    unsigned long homingStart = millis();
    while (millis() - homingStart < CLOSE_TIME_MS) {
        // Chờ thiết bị phản hồi hành trình đóng xong hoàn toàn
    }
    
    stopMotor(); // Dừng motor sau khi đã đóng hoàn toàn
    garageState = GARAGE_CLOSED; // Đặt trạng thái ban đầu là ĐÃ ĐÓNG
    Serial.println("[SYSTEM] HOMING DONE. GARAGE IS SECURELY CLOSED.");

    Serial.println();
    Serial.println("=================================");
    Serial.println(" SMART GARAGE DOOR ");
    Serial.println(" G = OPEN");
    Serial.println(" H = CLOSE");
    Serial.println(" ? = STATUS");
    Serial.println("=================================");
}

//==================================================
// LOOP
//==================================================
void loop()
{
    updateStateMachine();

    while (Serial.available())
    {
        char cmd = Serial.read();

        if (cmd == '\n' || cmd == '\r')
            continue;

        switch (cmd)
        {
            //--------------------------------------------------
            // OPEN
            //--------------------------------------------------
            case 'G':
            case 'g':

                if (garageState == GARAGE_CLOSED)
                {
                    Serial.println("[CMD] OPEN");
                    startOpen();
                }
                else
                {
                    Serial.println("[INFO] DOOR BUSY");
                }

                break;

            //--------------------------------------------------
            // CLOSE
            //--------------------------------------------------
            case 'H':
            case 'h':

                if (garageState == GARAGE_OPEN)
                {
                    Serial.println("[CMD] CLOSE");
                    startClose();
                }
                else
                {
                    Serial.println("[INFO] CLOSE IGNORED");
                }

                break;

            //--------------------------------------------------
            // STATUS
            //--------------------------------------------------
            case '?':

                printStatus();
                break;
        }
    }
}

//==================================================
// STATE MACHINE
//==================================================
void updateStateMachine()
{
    unsigned long now = millis();

    switch (garageState)
    {
        //--------------------------------------------------
        // ĐANG MỞ
        //--------------------------------------------------
        case GARAGE_OPENING:

            if (now - motorStartTime >= OPEN_TIME_MS)
            {
                stopMotor();

                garageState = GARAGE_OPEN;

                doorOpenedTime = now;

                Serial.println("[GARAGE] DOOR OPENED");
                Serial.println("[GARAGE] HOLD 15 SECONDS");
            }

            break;

        //--------------------------------------------------
        // ĐANG MỞ HOÀN TOÀN
        //--------------------------------------------------
        case GARAGE_OPEN:

            if (now - doorOpenedTime >= HOLD_OPEN_MS)
            {
                Serial.println("[GARAGE] AUTO CLOSE");
                startClose();
            }

            break;

        //--------------------------------------------------
        // ĐANG ĐÓNG
        //--------------------------------------------------
        case GARAGE_CLOSING:

            if (now - motorStartTime >= CLOSE_TIME_MS)
            {
                stopMotor();

                garageState = GARAGE_CLOSED;

                Serial.println("[GARAGE] DOOR CLOSED");
            }

            break;

        //--------------------------------------------------
        // ĐÃ ĐÓNG
        //--------------------------------------------------
        case GARAGE_CLOSED:
            break;
    }
}

//==================================================
// MỞ CỬA
//==================================================
void startOpen()
{
    digitalWrite(IN3_PIN, HIGH);
    digitalWrite(IN4_PIN, LOW);

    ledcWrite(PWM_CHANNEL, OPEN_SPEED);

    motorStartTime = millis();

    garageState = GARAGE_OPENING;

    Serial.println("[MOTOR] OPENING");
}

//==================================================
// ĐÓNG CỬA
//==================================================
void startClose()
{
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, HIGH);

    ledcWrite(PWM_CHANNEL, CLOSE_SPEED);

    motorStartTime = millis();

    garageState = GARAGE_CLOSING;

    Serial.println("[MOTOR] CLOSING");
}

//==================================================
// DỪNG MOTOR
//==================================================
void stopMotor()
{
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, LOW);

    ledcWrite(PWM_CHANNEL, 0);
}

//==================================================
// IN TRẠNG THÁI
//==================================================
void printStatus()
{
    switch (garageState)
    {
        case GARAGE_CLOSED:
            Serial.println("[STATUS] CLOSED");
            break;

        case GARAGE_OPENING:
            Serial.println("[STATUS] OPENING");
            break;

        case GarageState::GARAGE_OPEN:
            Serial.println("[STATUS] OPEN");
            break;

        case GARAGE_CLOSING:
            Serial.println("[STATUS] CLOSING");
            break;
    }
}