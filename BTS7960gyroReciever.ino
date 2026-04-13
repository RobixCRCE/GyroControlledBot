#include <WiFi.h>
#include <esp_now.h>

// ================= BTS7960 PINS =================

// LEFT BTS
#define L_EN_L 25
#define L_EN_R 26  
#define L_PWM  27
#define R_PWM  14

// RIGHT BTS
#define L2_EN_L 33
#define L2_EN_R 32
#define L2_PWM 4  
#define R2_PWM 15

#define PWM_FREQ 5000
#define PWM_RESOLUTION 8

int speedVal = 180;

// ================= DATA STRUCT =================
typedef struct struct_message {
  int a;
  int b;
  int c;
  int d;
} struct_message;

struct_message incomingData;

// ================= MOTOR CONTROL =================
void setLeft(int forwardPWM, int backwardPWM) {
  ledcWrite(L_PWM, forwardPWM);
  ledcWrite(R_PWM, backwardPWM);
}

void setRight(int forwardPWM, int backwardPWM) {
  ledcWrite(L2_PWM, forwardPWM);
  ledcWrite(R2_PWM, backwardPWM);
}

// ================= MOVEMENTS =================
void forward(int spd) {
  Serial.println("FORWARD");
  setLeft(spd, 0);
  setRight(spd, 0);
}

void backward(int spd) {
  Serial.println("BACKWARD");
  setLeft(0, spd);
  setRight(0, spd);
}

void turnLeft(int spd) {
  Serial.println("LEFT");
  setLeft(0, spd);
  setRight(spd, 0);
}

void turnRight(int spd) {
  Serial.println("RIGHT");
  setLeft(spd, 0);
  setRight(0, spd);
}

void stopAll() {
  Serial.println("STOP");
  setLeft(0, 0);
  setRight(0, 0);
}

// ================= ESP-NOW RECEIVE =================
void onReceive(const esp_now_recv_info *info, const uint8_t *data, int len) {

  memcpy(&incomingData, data, sizeof(incomingData));

  // Convert to usable signals
  int x = incomingData.c;  // RIGHT
  int y = incomingData.a;  // FORWARD
  int z = incomingData.b;  // BACKWARD
  int w = incomingData.d;  // LEFT

  // ================= DEADZONE FIX =================
  // (prevents small MPU noise triggering movement)

  if (abs(x - w) < 1) {  // cancel left/right noise
    x = 0;
    w = 0;
  }

  if (abs(y - z) < 1) {  // cancel forward/back noise
    y = 0;
    z = 0;
  }

  // ================= PRIORITY SYSTEM =================
  // Forward/back ALWAYS overrides left/right

  if (y == 1 && z == 0) {
    forward(speedVal);
    return;
  }

  if (z == 1 && y == 0) {
    backward(speedVal);
    return;
  }

  // Only allow turning if NO forward/back is active
  if (x == 1 && w == 0) {
    turnRight(speedVal);
    return;
  }

  if (w == 1 && x == 0) {
    turnLeft(speedVal);
    return;
  }

  stopAll();
}

void setup() {
  Serial.begin(115200);

  // Enable pins
  pinMode(L_EN_L, OUTPUT); digitalWrite(L_EN_L, HIGH);
  pinMode(L_EN_R, OUTPUT); digitalWrite(L_EN_R, HIGH);
  pinMode(L2_EN_L, OUTPUT); digitalWrite(L2_EN_L, HIGH);
  pinMode(L2_EN_R, OUTPUT); digitalWrite(L2_EN_R, HIGH);

  // PWM setup
  ledcAttach(L_PWM, PWM_FREQ, PWM_RESOLUTION);
  ledcAttach(R_PWM, PWM_FREQ, PWM_RESOLUTION);
  ledcAttach(L2_PWM, PWM_FREQ, PWM_RESOLUTION);
  ledcAttach(R2_PWM, PWM_FREQ, PWM_RESOLUTION);

  stopAll();

  // ESP-NOW
  WiFi.mode(WIFI_STA);

  Serial.print("Receiver MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  Serial.println("ROBIX BOT ESP-NOW READY 🚀");
}

void loop() {
}