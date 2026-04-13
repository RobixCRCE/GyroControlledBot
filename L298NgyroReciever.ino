#include <WiFi.h>
#include <esp_now.h>

// ================= MOTOR PINS =================
#define RPWM1 18
#define LPWM1 19
#define RPWM2 23
#define LPWM2 22

#define pwmPin1 21
#define pwmPin2 4

int speedValue = 200; // you can tweak this

// ================= DATA STRUCT =================
typedef struct struct_message {
  int a;
  int b;
  int c;
  int d;
} struct_message;

struct_message incomingData;

// ================= MOTOR FUNCTIONS =================
void stopBot() {
  digitalWrite(RPWM1, LOW);
  digitalWrite(LPWM1, LOW);
  digitalWrite(RPWM2, LOW);
  digitalWrite(LPWM2, LOW);
  analogWrite(pwmPin1, 0);
  analogWrite(pwmPin2, 0);
}

void forward() {
  digitalWrite(RPWM1, LOW);
  digitalWrite(LPWM1, HIGH);
  digitalWrite(RPWM2, LOW);
  digitalWrite(LPWM2, HIGH);
  analogWrite(pwmPin1, speedValue);
  analogWrite(pwmPin2, speedValue);
}

void backward() {
  digitalWrite(RPWM1, HIGH);
  digitalWrite(LPWM1, LOW);
  digitalWrite(RPWM2, HIGH);
  digitalWrite(LPWM2, LOW);
  analogWrite(pwmPin1, speedValue);
  analogWrite(pwmPin2, speedValue);
}

void rightTurn() {
  digitalWrite(RPWM1, LOW);
  digitalWrite(LPWM1, HIGH);
  digitalWrite(RPWM2, HIGH);
  digitalWrite(LPWM2, LOW);
  analogWrite(pwmPin1, speedValue);
  analogWrite(pwmPin2, speedValue);
}

void leftTurn() {
  digitalWrite(RPWM1, HIGH);
  digitalWrite(LPWM1, LOW);
  digitalWrite(RPWM2, LOW);
  digitalWrite(LPWM2, HIGH);
  analogWrite(pwmPin1, speedValue);
  analogWrite(pwmPin2, speedValue);
}

// ================= ESP-NOW RECEIVE =================
void onReceive(const esp_now_recv_info *info, const uint8_t *data, int len) {

  memcpy(&incomingData, data, sizeof(incomingData));

  Serial.print("a: "); Serial.print(incomingData.a);
  Serial.print(" b: "); Serial.print(incomingData.b);
  Serial.print(" c: "); Serial.print(incomingData.c);
  Serial.print(" d: "); Serial.println(incomingData.d);

  // ================= CONTROL LOGIC =================
  if (incomingData.a == 1) {
    forward();
    Serial.println("FORWARD");
  }
  else if (incomingData.b == 1) {
    backward();
    Serial.println("BACKWARD");
  }
  else if (incomingData.c == 1) {
    rightTurn();
    Serial.println("RIGHT");
  }
  else if (incomingData.d == 1) {
    leftTurn();
    Serial.println("LEFT");
  }
  else {
    stopBot();
    Serial.println("STOP");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(RPWM1, OUTPUT);
  pinMode(LPWM1, OUTPUT);
  pinMode(RPWM2, OUTPUT);
  pinMode(LPWM2, OUTPUT);
  pinMode(pwmPin1, OUTPUT);
  pinMode(pwmPin2, OUTPUT);

  stopBot();

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  Serial.println("Receiver Ready 🚀");
}

void loop() {
}