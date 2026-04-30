// --- CODE CHO KÊNH TRUYỀN (CHANNEL) ---
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define TX_PIN 17
#define RX_PIN 16

// Cấu hình xác suất lỗi (BSC)
#define ERROR_PROBABILITY 30 // 30% cơ hội xảy ra lỗi để dễ demo

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
  
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 alloc failed"));
    for(;;);
  }
  display.display();
  delay(1000);
}

void loop() {
  if (Serial2.available() >= 4) { // Đợi đủ 4 byte gói tin
    if (Serial2.read() == 0xAA) { // Kiểm tra Start Byte
      uint8_t data = Serial2.read();
      uint8_t crc = Serial2.read();
      uint8_t endByte = Serial2.read();

      if (endByte == 0xBB) {
        // --- MÔ PHỎNG KÊNH BSC ---
        bool errorInjected = false;
        uint8_t corruptedData = data;
        
        // Random từ 0-99. Nếu < 30 thì tạo lỗi đảo bit
        if (random(100) < ERROR_PROBABILITY) {
          int bitToFlip = random(0, 8); // Chọn bit ngẫu nhiên từ 0-7
          corruptedData ^= (1 << bitToFlip); // Đảo bit (XOR)
          errorInjected = true;
        }

        // Hiển thị OLED
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0,0);
        display.println("--- CHANNEL BSC ---");
        display.print("In:  "); display.println(data);
        display.print("Out: "); display.println(corruptedData);
        display.print("Status: "); 
        if(errorInjected) display.println("BIT FLIP!");
        else display.println("Clean");
        display.display();

        // Forward sang Rx
        Serial2.write(0xAA);
        Serial2.write(corruptedData); // Gửi dữ liệu (có thể đã bị lỗi)
        Serial2.write(crc);           // Gửi CRC gốc
        Serial2.write(0xBB);
      }
    }
  }
}