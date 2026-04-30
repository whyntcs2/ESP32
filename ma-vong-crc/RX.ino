// --- CODE CHO MÁY THU (RX) - ĐÃ SỬA LỖI HIỂN THỊ ---
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
// Reset pin not used on 4-pin OLEDs
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define TX_PIN 17
#define RX_PIN 16

// Hàm tính CRC-8 (Phải giống hệt Tx)
uint8_t calculateCRC8(uint8_t data) {
  uint8_t crc = 0x00;
  uint8_t extract;
  uint8_t sum;
  for(int i = 0; i < 8; i++) {
    extract = crc & 0x80;
    sum = (crc ^ (data << i)) & 0x80;
    crc = (crc << 1);
    if (extract != 0 || sum != 0) crc = crc ^ 0x07;
  }
  return crc;
}

void setup() {
  Serial.begin(115200);
  // Khởi động Serial2 để nhận dữ liệu
  Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
  
  // --- PHẦN SỬA LỖI HIỂN THỊ Ở ĐÂY ---
  // Thử địa chỉ 0x3C. Nếu không lên thì thử 0x3D
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Dừng chương trình nếu không tìm thấy màn hình
  }
  
  display.clearDisplay();      // Xóa bộ đệm trên ESP32
  display.display();           // Gửi lệnh xóa ra màn hình thật ngay lập tức!

  // Hiển thị thông báo chờ (Tùy chọn, để biết mạch đã chạy)
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 20);
  display.println("RX READY...");
  display.println("Waiting for data");
  display.display();
  // ------------------------------------
}

void loop() {
  if (Serial2.available() >= 4) {
    if (Serial2.read() == 0xAA) {
      uint8_t receivedData = Serial2.read();
      uint8_t receivedCRC = Serial2.read();
      uint8_t endByte = Serial2.read();

      if (endByte == 0xBB) {
        uint8_t calculatedCRC = calculateCRC8(receivedData);
        uint8_t finalData = receivedData;
        String statusMsg = "OK";

        // --- QUY TRÌNH SỬA LỖI (ERROR CORRECTION) ---
        if (calculatedCRC != receivedCRC) {
          statusMsg = "Error Detected!";
          bool corrected = false;
          
          // Vét cạn: Thử đảo lần lượt từng bit từ 0 đến 7
          for (int i = 0; i < 8; i++) {
            uint8_t testData = receivedData ^ (1 << i); // Thử đảo bit thứ i
            if (calculateCRC8(testData) == receivedCRC) {
              finalData = testData; // Đã tìm ra dữ liệu gốc!
              statusMsg = "Fixed Bit " + String(i);
              corrected = true;
              break;
            }
          }
          
          if (!corrected) {
            statusMsg = "Unfixable!"; // Sai nhiều hơn 1 bit
          }
        }

        // Hiển thị kết quả
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        
        display.setCursor(0,0);
        display.println("--- RECEIVER ---");
        
        // Hiển thị dữ liệu thô nhận được (để debug)
        display.print("Raw Rx: "); display.println(receivedData);
        
        display.print("Status: "); display.println(statusMsg);
        
        display.drawLine(0, 35, 128, 35, SSD1306_WHITE);
        display.setTextSize(2);
        display.setCursor(0, 40);
        display.print("Temp:"); display.print(finalData); display.print("C");
        display.display(); // Cập nhật màn hình với dữ liệu mới
      }
    }
  }
}