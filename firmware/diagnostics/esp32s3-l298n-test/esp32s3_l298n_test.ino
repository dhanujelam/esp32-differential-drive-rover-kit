// Credentials removed for public repo; see README / *.example.h

// ============================================================
//  Robot Car â L298N Motor Test
//  ESP32-S3 DevKitC-1
//  Pins: GPIO4=IN1, GPIO5=IN2, GPIO6=IN3, GPIO7=IN4
//        GPIO10=ENA (PWM), GPIO11=ENB (PWM)
// ============================================================

// --- Pin Definitions ---
#define IN1  4
#define IN2  5
#define IN3  6
#define IN4  7
#define ENA  10   // Motor A speed (PWM)
#define ENB  11   // Motor B speed (PWM)

// --- LEDC PWM Config (ESP32-S3 hardware PWM) ---
#define PWM_FREQ       1000   // 1kHz
#define PWM_RESOLUTION 8      // 8-bit = 0 to 255
#define CHANNEL_A      0      // LEDC channel for Motor A
#define CHANNEL_B      1      // LEDC channel for Motor B

// --- Speed (0-255) ---
#define FULL_SPEED   200
#define HALF_SPEED   120
#define STOP           0

// ============================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== Motor Test Starting ===");

  // Direction pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Setup LEDC PWM channels
  ledcSetup(CHANNEL_A, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(CHANNEL_B, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(ENA, CHANNEL_A);
  ledcAttachPin(ENB, CHANNEL_B);

  // Start with motors stopped
  stopMotors();
  Serial.println("Setup done. Starting test sequence...");
  delay(2000);
}

// ============================================================
void loop() {

  // --- TEST 1: Move FORWARD ---
  Serial.println(">> FORWARD (full speed)");
  moveForward(FULL_SPEED);
  delay(2000);
  stopMotors();
  delay(1000);

  // --- TEST 2: Move BACKWARD ---
  Serial.println(">> BACKWARD (full speed)");
  moveBackward(FULL_SPEED);
  delay(2000);
  stopMotors();
  delay(1000);

  // --- TEST 3: Turn LEFT ---
  Serial.println(">> TURN LEFT");
  turnLeft(HALF_SPEED);
  delay(1500);
  stopMotors();
  delay(1000);

  // --- TEST 4: Turn RIGHT ---
  Serial.println(">> TURN RIGHT");
  turnRight(HALF_SPEED);
  delay(1500);
  stopMotors();
  delay(1000);

  // --- TEST 5: Speed ramp up and down ---
  Serial.println(">> SPEED RAMP (forward)");
  for (int spd = 0; spd <= 255; spd += 5) {
    moveForward(spd);
    delay(30);
  }
  for (int spd = 255; spd >= 0; spd -= 5) {
    moveForward(spd);
    delay(30);
  }
  stopMotors();
  delay(1000);

  // --- TEST 6: Motor A only (left wheel check) ---
  Serial.println(">> MOTOR A ONLY (left wheel)");
  motorA(true, FULL_SPEED);
  motorB(true, STOP);
  delay(2000);
  stopMotors();
  delay(1000);

  // --- TEST 7: Motor B only (right wheel check) ---
  Serial.println(">> MOTOR B ONLY (right wheel)");
  motorA(true, STOP);
  motorB(true, FULL_SPEED);
  delay(2000);
  stopMotors();
  delay(3000);  // pause before repeating

  Serial.println("== Cycle complete. Repeating... ==\n");
}

// ============================================================
//  MOTOR CONTROL FUNCTIONS
// ============================================================

void moveForward(int speed) {
  motorA(true,  speed);   // Motor A forward
  motorB(true,  speed);   // Motor B forward
}

void moveBackward(int speed) {
  motorA(false, speed);   // Motor A backward
  motorB(false, speed);   // Motor B backward
}

void turnLeft(int speed) {
  motorA(false, speed);   // Motor A backward
  motorB(true,  speed);   // Motor B forward
}

void turnRight(int speed) {
  motorA(true,  speed);   // Motor A forward
  motorB(false, speed);   // Motor B backward
}

void stopMotors() {
  motorA(true, STOP);
  motorB(true, STOP);
  Serial.println("   [STOPPED]");
}

// ---- Individual motor control ----
// forward=true  â forward direction
// forward=false â backward direction
// speed = 0 to 255

void motorA(bool forward, int speed) {
  digitalWrite(IN1, forward ? HIGH : LOW);
  digitalWrite(IN2, forward ? LOW  : HIGH);
  ledcWrite(CHANNEL_A, speed);
}

void motorB(bool forward, int speed) {
  digitalWrite(IN3, forward ? HIGH : LOW);
  digitalWrite(IN4, forward ? LOW  : HIGH);
  ledcWrite(CHANNEL_B, speed);
}

