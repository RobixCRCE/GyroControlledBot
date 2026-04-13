#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <math.h>

#define MPU_ADDR 0x68
#define ACCEL_XOUT_H 0x3B
#define PWR_MGMT_1 0x6B

#define SDA_PIN 4
#define SCL_PIN 5

// Receiver MAC
uint8_t receiverMAC[] = {0x6C, 0xC8, 0x40, 0x4F, 0xBC, 0x3C};// Data structure
typedef struct struct_message {
  int a;
  int b;
  int c;
  int d;
} struct_message;

struct_message data;

// MPU variables
float originX = 0, originY = 0;
float smoothX = 0, smoothY = 0;

const float X_THRESHOLD = 50.0;
const float Y_THRESHOLD = 60.0;

// ESP-NOW send callback
void onSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Sent OK" : "Send Fail");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n--- SYSTEM START ---");

  // WiFi + ESP-NOW
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_register_send_cb(onSent);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  esp_now_add_peer(&peerInfo);

  // MPU setup
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(PWR_MGMT_1);
  Wire.write(0);
  Wire.endTransmission(true);

  Serial.println("MPU6050 Connected");
  Serial.println("Calibrating... DO NOT MOVE");

  long sumX = 0, sumY = 0;
  int samples = 500;

  for (int i = 0; i < samples; i++) {
    int16_t ax, ay, az;
    readAccel(ax, ay, az);
    sumX += ax;
    sumY += ay;
    delay(5);
  }

  originX = (float)sumX / samples;
  originY = (float)sumY / samples;

  Serial.println("Calibration Done");
  Serial.println("--------------------------------");
}

void loop() {
  int16_t ax, ay, az;
  readAccel(ax, ay, az);

  float calX = (float)ax - originX;
  float calY = (float)ay - originY;

  float rawTiltX = atan2(calY, (float)az) * 180.0 / M_PI;
  float rawTiltY = atan2(calX, (float)az) * 180.0 / M_PI;

  // Smoothing
  smoothX = (smoothX * 0.9) + (rawTiltX * 0.1);
  smoothY = (smoothY * 0.9) + (rawTiltY * 0.1);

// Default all to 0
data.a = 0;
data.b = 0;
data.c = 0;
data.d = 0;

// -------- AXIS LOCK LOGIC --------

// X has priority
if (smoothX > X_THRESHOLD) {
  data.a = 1;   // Forward
}
else if (smoothX < -X_THRESHOLD) {
  data.b = 1;   // Backward
}
// Only check Y if X is neutral
else {
  if (smoothY > Y_THRESHOLD) {
    data.c = 1; // Right
  }
  else if (smoothY < -Y_THRESHOLD) {
    data.d = 1; // Left
  }
}

  // Debug print
  Serial.print("X: "); Serial.print(smoothX);
  Serial.print(" | Y: "); Serial.print(smoothY);
  Serial.print(" || a: "); Serial.print(data.a);
  Serial.print(" b: "); Serial.print(data.b);
  Serial.print(" c: "); Serial.print(data.c);
  Serial.print(" d: "); Serial.println(data.d);

  // Send data
  esp_now_send(receiverMAC, (uint8_t *)&data, sizeof(data));

  delay(20); // fast update
}

// MPU read
void readAccel(int16_t &ax, int16_t &ay, int16_t &az) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(ACCEL_XOUT_H);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 6, true);

  if (Wire.available() >= 6) {
    ax = Wire.read() << 8 | Wire.read();
    ay = Wire.read() << 8 | Wire.read();
    az = Wire.read() << 8 | Wire.read();
  }
}