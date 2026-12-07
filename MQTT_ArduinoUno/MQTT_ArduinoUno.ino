#include <Wire.h>
#include <DHT.h>

#define DHTPIN 12      
#define DHTTYPE DHT11  
#define SOIL_PIN A0    
#define LED_PIN 11     
#define SLAVE_ADDRESS 7 

DHT dht(DHTPIN, DHTTYPE);

String sensorData = "T:00.0,S:000";
unsigned long lastReadTime = 0;

void setup() {
  Serial.begin(9600);
  dht.begin();
  
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  Wire.begin(SLAVE_ADDRESS);
  Wire.onReceive(receiveEvent); 
  Wire.onRequest(requestEvent); 
  
  Serial.println("Arduino Slave (I2C) san sang!");
}

void loop() {
  // 1. Cập nhật dữ liệu cảm biến đa nhiệm 
  if (millis() - lastReadTime > 2000) {
    float temp = dht.readTemperature();
    int soilAnalog = analogRead(SOIL_PIN);
    
    // Map giá trị Analog (0-1023) sang % (0-100)
    int soilPercent = map(soilAnalog, 1023, 0, 0, 100);
    
    if (!isnan(temp)) {
      // Đóng gói dữ liệu thành chuỗi (VD: "T:28.5,S:60")
      sensorData = "T:" + String(temp, 1) + ",S:" + String(soilPercent);
    }
    lastReadTime = millis();
  }
}

// Hàm ngắt: Nhận lệnh điều khiển (Bật/Tắt thiết bị) từ ESP32
void receiveEvent(int len) {
  String cmd = "";
  while (Wire.available()) {
    char c = Wire.read();
    cmd += c;
  }
  
  if (cmd == "L1") { 
    digitalWrite(LED_PIN, HIGH);
    Serial.println("Nhan tu ESP32: BAT LED");
  } else if (cmd == "L0") {
    digitalWrite(LED_PIN, LOW);
    Serial.println("Nhan tu ESP32: TAT LED");
  }
}

// Hàm ngắt: Phản hồi số liệu khi ESP32 yêu cầu
void requestEvent() {
  Wire.write(sensorData.c_str());
  Serial.println("Da gui cho ESP32: " + sensorData); 
}