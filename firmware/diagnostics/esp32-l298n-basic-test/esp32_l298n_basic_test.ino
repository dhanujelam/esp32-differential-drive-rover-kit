// Credentials removed for public repo; see README / *.example.h

/*
 * ESP32 L298N Motor Hardware Diagnostic Test
 * (Using NEW Right-Side Straight-Line Pin Configuration)
 * 
 * SEQUENCE:
 * 1. Both Motors Forward (2 seconds)
 * 2. Stop (1 second)
 * 3. Both Motors Backward (2 seconds)
 * 4. Stop (1 second)
 * 5. Left Motor Only Forward (2 seconds)
 * 6. Right Motor Only Forward (2 seconds)
 * 7. Stop (5 seconds)
 * Repeat.
 */

// ==========================================
// NEW RIGHT-SIDE PIN CONFIGURATION
// ==========================================

// LEFT MOTOR (Motor A)
const int ENA = 16; 
const int IN1 = 17; 
const int IN2 = 5; 

// RIGHT MOTOR (Motor B)
const int ENB = 21; 
const int IN3 = 18; 
const int IN4 = 19; 

// ==========================================

// PWM Settings (ESP32 Core 2.x API)
const int pwmFreq = 5000;
const int pwmResolution = 8;
const int leftChannel = 0;
const int rightChannel = 1;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting Motor Diagnostic Test...");

  // Initialize Pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Initialize PWM
  ledcSetup(leftChannel, pwmFreq, pwmResolution);
  ledcSetup(rightChannel, pwmFreq, pwmResolution);
  ledcAttachPin(ENA, leftChannel);
  ledcAttachPin(ENB, rightChannel);
  
  // Set speed to 200 (out of 255)
  ledcWrite(leftChannel, 200);
  ledcWrite(rightChannel, 200);
}

void loop() {
  // 1. FORWARD
  Serial.println("Testing: Both Motors FORWARD");
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  delay(2000);

  // 2. STOP
  Serial.println("Testing: STOP");
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  delay(1000);

  // 3. BACKWARD
  Serial.println("Testing: Both Motors BACKWARD");
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
  delay(2000);

  // 4. STOP
  Serial.println("Testing: STOP");
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  delay(1000);
  
  // 5. LEFT MOTOR ONLY
  Serial.println("Testing: LEFT MOTOR ONLY");
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);
  delay(2000);

  // 6. RIGHT MOTOR ONLY
  Serial.println("Testing: RIGHT MOTOR ONLY");
  digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  delay(2000);

  // 7. STOP & WAIT
  Serial.println("Test Cycle Complete. Waiting 5 seconds...\n");
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  delay(5000);
}
