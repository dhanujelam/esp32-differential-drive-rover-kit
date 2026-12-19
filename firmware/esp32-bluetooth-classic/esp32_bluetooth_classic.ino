// Credentials removed for public repo; see README / *.example.h

/*
 * ESP32 Bluetooth Differential Drive Robot
 * Controlled via Bluetooth Classic Serial
 * 
 * Target Board: ESP32 Dev Module
 * ESP32 Arduino Core: 2.x (Uses ledcSetup API)
 */

#include "BluetoothSerial.h"

// Check if Bluetooth is enabled in the Core
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

// Create Bluetooth Serial object
BluetoothSerial SerialBT;

// ==========================================
// PIN DEFINITIONS
// ==========================================

// LEFT MOTOR (Motor A)
const int ENA = 14; // PWM Speed Control
const int IN1 = 27; // Direction 1
const int IN2 = 26; // Direction 2

// RIGHT MOTOR (Motor B)
const int ENB = 32; // PWM Speed Control
const int IN3 = 25; // Direction 1
const int IN4 = 33; // Direction 2

// ==========================================
// PWM & SPEED SETTINGS
// ==========================================
const int pwmFreq = 5000;      // 5 kHz PWM frequency
const int pwmResolution = 8;   // 8-bit resolution (0-255)
const int leftChannel = 0;     // PWM Channel for Left Motor
const int rightChannel = 1;    // PWM Channel for Right Motor
int currentSpeed = 200;        // Default speed (0 = stop, 255 = max)

// ==========================================
// SETUP FUNCTION
// ==========================================
void setup() {
  Serial.begin(115200);
  
  // 1. Initialize Motor Direction Pins as Outputs
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // 2. Initialize PWM using ESP32 Core 2.x API
  ledcSetup(leftChannel, pwmFreq, pwmResolution);
  ledcSetup(rightChannel, pwmFreq, pwmResolution);
  ledcAttachPin(ENA, leftChannel);
  ledcAttachPin(ENB, rightChannel);

  // 3. Safety Stop on Startup
  stopMotors();

  // 4. Start Bluetooth Server
  SerialBT.begin("ESP32_BOT"); // Bluetooth device name
  Serial.println("\n--- ESP32 Bluetooth Robot Ready ---");
  Serial.println("Pair your phone with 'ESP32_BOT'");
}

// ==========================================
// MAIN LOOP FUNCTION
// ==========================================
void loop() {
  // Check if data is available from Bluetooth
  if (SerialBT.available()) {
    char command = SerialBT.read(); // Read the incoming character
    
    // Ignore newline and carriage return characters sent by some terminal apps
    if (command == '\n' || command == '\r') {
      return; 
    }

    Serial.print("Received Command: ");
    Serial.println(command);

    // Execute corresponding movement
    switch (command) {
      case 'F':
      case 'f':
        moveForward();
        break;
      case 'B':
      case 'b':
        moveBackward();
        break;
      case 'L':
      case 'l':
        turnLeft();
        break;
      case 'R':
      case 'r':
        turnRight();
        break;
      case 'G':
      case 'g':
        rotateLeft();
        break;
      case 'I':
      case 'i':
        rotateRight();
        break;
      case 'S':
      case 's':
        stopMotors();
        break;
      default:
        // SAFETY FEATURE: Stop motors if an invalid command is received
        Serial.println("Invalid command! Stopping motors for safety.");
        stopMotors();
        break;
    }
  }
}

// ==========================================
// MOVEMENT FUNCTIONS
// ==========================================

void stopMotors() {
  // Set PWM to 0 and all direction pins to LOW
  ledcWrite(leftChannel, 0);
  ledcWrite(rightChannel, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  Serial.println("Action: STOP");
}

void moveForward() {
  ledcWrite(leftChannel, currentSpeed);
  ledcWrite(rightChannel, currentSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Action: FORWARD");
}

void moveBackward() {
  ledcWrite(leftChannel, currentSpeed);
  ledcWrite(rightChannel, currentSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  Serial.println("Action: BACKWARD");
}

void turnLeft() {
  // Arc turn: Left motor slower, right motor normal
  ledcWrite(leftChannel, currentSpeed / 3);
  ledcWrite(rightChannel, currentSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Action: TURN LEFT (Arc)");
}

void turnRight() {
  // Arc turn: Left motor normal, right motor slower
  ledcWrite(leftChannel, currentSpeed);
  ledcWrite(rightChannel, currentSpeed / 3);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Action: TURN RIGHT (Arc)");
}

void rotateLeft() {
  // Spot turn: Left motor reverse, Right motor forward
  ledcWrite(leftChannel, currentSpeed);
  ledcWrite(rightChannel, currentSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Action: ROTATE LEFT (Spot)");
}

void rotateRight() {
  // Spot turn: Left motor forward, Right motor reverse
  ledcWrite(leftChannel, currentSpeed);
  ledcWrite(rightChannel, currentSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  Serial.println("Action: ROTATE RIGHT (Spot)");
}
