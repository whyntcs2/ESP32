// --- CODE CHO MÁY PHÁT (TX) ---
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <LiquidCrystal_I2C.h>

#define TX_PIN 17
#define RX_PIN 16

Adafruit_AHTX0 aht;
LiquidCrystal_I2C lcd(0x27, 16, 2); // Địa chỉ LCD thường là 0x27

// Hàm tính CRC-8 (Đa thức 0x07)
uint8_t calculateCRC8(uint8_t data) {
  uint8_t crc = 0x00;
  uint8_t extract;
  uint8_t sum;
  for(int i = 0; i < 8; i++) {
    extract = crc & 0x80;
    sum = (crc ^ (data << i)) & 0x80; // XOR
    crc = (crc << 1);
    if (extract != 0 || sum != 0) crc = crc ^ 0x07;
  }
  return crc;
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN); // Giao tiếp với Channel
  
  lcd.init();
  lcd.backlight();
  
  if (!aht.begin()) {
    lcd.print("AHT20 Error!");
    while (1) delay(10);
  }
}

void loop() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp); // Đọc nhiệt độ

  int tempVal = (int)temp.temperature; // Lấy phần nguyên (VD: 25)
  uint8_t dataByte = (uint8_t)tempVal;
  uint8_t crcByte = calculateCRC8(dataByte); // Tạo mã CRC

  // Hiển thị LCD
  lcd.setCursor(0, 0);
  lcd.print("Temp: "); lcd.print(tempVal); lcd.print(" C");
  lcd.setCursor(0, 1);
  lcd.print("CRC: 0x"); lcd.print(crcByte, HEX);

  // Gửi gói tin: [Start][Data][CRC][End] (Thêm start/end để đồng bộ)
  Serial2.write(0xAA);     // Start byte
  Serial2.write(dataByte); // Dữ liệu nhiệt độ
  Serial2.write(crcByte);  // Mã kiểm lỗi
  Serial2.write(0xBB);     // End byte

  delay(2000); // Gửi mỗi 2 giây
}