#define RF300_PIN 25

void setup()
{
    Serial.begin(115200);

    pinMode(RF300_PIN, OUTPUT);

    // Tắt RF300 khi khởi động
    digitalWrite(RF300_PIN, LOW);

    Serial.println("===== TEST RF300 =====");
    Serial.println("1 = ON");
    Serial.println("0 = OFF");
}

void loop()
{
    if (Serial.available())
    {
        char cmd = Serial.read();

        if (cmd == '1')
        {
            digitalWrite(RF300_PIN, HIGH);
            Serial.println("RF300 ON");
        }

        if (cmd == '0')
        {
            digitalWrite(RF300_PIN, LOW);
            Serial.println("RF300 OFF");
        }
    }
}