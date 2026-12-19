// Credentials removed for public repo; see README / *.example.h

/*
 * ESP32 Differential Drive Robot
 * Web-controlled via AsyncWebServer
 * 
 * Hardware:
 * - ESP32 Dev Board
 * - L298N Motor Driver
 * - 2x DC Motors
 * 
 * Wiring:
 * LEFT MOTOR:
 * - ENA -> GPIO 14 (PWM)
 * - IN1 -> GPIO 27
 * - IN2 -> GPIO 26
 * 
 * RIGHT MOTOR:
 * - ENB -> GPIO 32 (PWM)
 * - IN3 -> GPIO 25
 * - IN4 -> GPIO 33
 */

#include <WiFi.h>
#include <AsyncTCP.h>          // https://github.com/me-no-dev/AsyncTCP
#include <ESPAsyncWebServer.h> // https://github.com/me-no-dev/ESPAsyncWebServer

// ---- MOTOR PINS ----
// Left Motor
const int ENA = 14;
const int IN1 = 27;
const int IN2 = 26;

// Right Motor
const int ENB = 32;
const int IN3 = 25;
const int IN4 = 33;

// ---- PWM SETTINGS ----
const int freq = 5000;
const int leftChannel = 0;
const int rightChannel = 1;
const int resolution = 8; // 8-bit resolution (0-255)

// ---- STATE ----
int currentSpeed = 200; // Default speed

// ---- WIFI CREDENTIALS ----
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

AsyncWebServer server(80);

// ---- WEBPAGE HTML/CSS/JS ----
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
  <title>ESP32 Robot Control</title>
  <style>
    :root {
      --bg: #121212;
      --primary: #00e5ff;
      --danger: #ff1744;
      --surface: #1e1e1e;
      --text: #ffffff;
    }
    body { 
      font-family: 'Segoe UI', Roboto, Helvetica, sans-serif; 
      background-color: var(--bg); 
      color: var(--text); 
      text-align: center; 
      margin: 0; 
      padding: 10px; 
      touch-action: manipulation;
      user-select: none;
      -webkit-user-select: none;
    }
    h1 { color: var(--primary); text-transform: uppercase; letter-spacing: 2px; font-size: 24px; margin-top: 20px;}
    
    #status-box {
      background: var(--surface);
      border-radius: 8px;
      padding: 10px;
      margin: 15px auto;
      max-width: 300px;
      border-left: 5px solid var(--primary);
    }
    #status { font-size: 1.2em; color: var(--primary); font-weight: bold; margin: 0; }
    
    .slider-container { 
      margin: 20px auto; 
      max-width: 350px; 
      background: var(--surface);
      padding: 15px;
      border-radius: 12px;
    }
    .slider { 
      -webkit-appearance: none; 
      width: 100%; 
      height: 10px; 
      border-radius: 5px; 
      background: #333; 
      outline: none; 
      margin-top: 10px;
    }
    .slider::-webkit-slider-thumb { 
      -webkit-appearance: none; 
      appearance: none; 
      width: 25px; 
      height: 25px; 
      border-radius: 50%; 
      background: var(--primary); 
      cursor: pointer; 
      box-shadow: 0 0 10px var(--primary);
    }
    
    .control-panel { 
      display: grid; 
      grid-template-columns: repeat(3, 1fr); 
      gap: 12px; 
      max-width: 350px; 
      margin: 20px auto; 
    }
    button { 
      background-color: var(--surface); 
      border: 2px solid #333; 
      color: var(--text); 
      padding: 20px 10px; 
      font-size: 16px; 
      border-radius: 12px; 
      cursor: pointer; 
      transition: all 0.2s; 
      -webkit-tap-highlight-color: transparent;
      font-weight: bold;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      gap: 5px;
    }
    button span { font-size: 24px; }
    button:active { 
      background-color: var(--primary); 
      color: var(--bg); 
      border-color: var(--primary);
      transform: scale(0.95);
    }
    .btn-stop {
      border-color: var(--danger);
      color: var(--danger);
    }
    .btn-stop:active {
      background-color: var(--danger);
      color: white;
    }
    .estop { 
      background-color: var(--danger); 
      border-color: var(--danger); 
      color: white; 
      grid-column: 1 / -1; 
      padding: 20px;
      font-size: 18px;
      letter-spacing: 1px;
    }
    .estop:active { background-color: #d50000; }
  </style>
</head>
<body>
  <h1>Rover Command</h1>
  
  <div id="status-box">
    <p id="status">IDLE</p>
  </div>
  
  <div class="slider-container">
    <label for="speedSlider"><b>SPEED:</b> <span id="speedValue">200</span> / 255</label>
    <input type="range" min="0" max="255" value="200" class="slider" id="speedSlider">
  </div>

  <div class="control-panel">
    <button onmousedown="sendCmd('rotate_left')" onmouseup="sendCmd('stop')" ontouchstart="sendCmd('rotate_left')" ontouchend="sendCmd('stop')"><span>&#8634;</span> Q</button>
    <button onmousedown="sendCmd('forward')" onmouseup="sendCmd('stop')" ontouchstart="sendCmd('forward')" ontouchend="sendCmd('stop')"><span>&#8593;</span> W</button>
    <button onmousedown="sendCmd('rotate_right')" onmouseup="sendCmd('stop')" ontouchstart="sendCmd('rotate_right')" ontouchend="sendCmd('stop')"><span>&#8635;</span> E</button>
    
    <button onmousedown="sendCmd('left')" onmouseup="sendCmd('stop')" ontouchstart="sendCmd('left')" ontouchend="sendCmd('stop')"><span>&#8592;</span> A</button>
    <button class="btn-stop" onmousedown="sendCmd('stop')" ontouchstart="sendCmd('stop')"><span>&#9724;</span> STOP</button>
    <button onmousedown="sendCmd('right')" onmouseup="sendCmd('stop')" ontouchstart="sendCmd('right')" ontouchend="sendCmd('stop')"><span>&#8594;</span> D</button>
    
    <div></div>
    <button onmousedown="sendCmd('backward')" onmouseup="sendCmd('stop')" ontouchstart="sendCmd('backward')" ontouchend="sendCmd('stop')"><span>&#8595;</span> S</button>
    <div></div>

    <button class="estop" onclick="sendCmd('stop')">EMERGENCY STOP (SPACE)</button>
  </div>

  <script>
    let currentSpeed = 200;
    const statusEl = document.getElementById("status");
    const speedValEl = document.getElementById("speedValue");
    let activeKey = null;

    document.getElementById("speedSlider").oninput = function() {
      currentSpeed = this.value;
      speedValEl.innerText = currentSpeed;
      fetch(`/cmd?action=speed&value=${currentSpeed}`).catch(e => console.error(e));
    }

    function sendCmd(action) {
      statusEl.innerText = action.replace('_', ' ').toUpperCase();
      if(action === 'stop') statusEl.innerText = 'IDLE';
      fetch(`/cmd?action=${action}`).catch(e => console.error(e));
    }

    document.addEventListener('keydown', function(e) {
      if(e.repeat) return; 
      const key = e.key.toLowerCase();
      
      switch(key) {
        case 'w': sendCmd('forward'); activeKey=key; break;
        case 's': sendCmd('backward'); activeKey=key; break;
        case 'a': sendCmd('left'); activeKey=key; break;
        case 'd': sendCmd('right'); activeKey=key; break;
        case 'q': sendCmd('rotate_left'); activeKey=key; break;
        case 'e': sendCmd('rotate_right'); activeKey=key; break;
        case ' ': sendCmd('stop'); activeKey=null; break;
      }
    });

    document.addEventListener('keyup', function(e) {
      const key = e.key.toLowerCase();
      if(key === activeKey) {
        sendCmd('stop');
        activeKey = null;
      }
    });

    // Prevent context menu on long press on mobile
    window.oncontextmenu = function(event) {
      event.preventDefault();
      event.stopPropagation();
      return false;
    };
  </script>
</body>
</html>
)rawliteral";

// ---- MOTOR CONTROL FUNCTIONS ----

void stopMotors() {
  ledcWrite(leftChannel, 0);
  ledcWrite(rightChannel, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  Serial.println("Robot: STOP");
}

void moveForward(int speed) {
  ledcWrite(leftChannel, speed);
  ledcWrite(rightChannel, speed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Robot: FORWARD");
}

void moveBackward(int speed) {
  ledcWrite(leftChannel, speed);
  ledcWrite(rightChannel, speed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  Serial.println("Robot: BACKWARD");
}

void moveLeft(int speed) {
  // Arc turn: Left motor slower, right motor forward
  ledcWrite(leftChannel, speed / 3); 
  ledcWrite(rightChannel, speed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Robot: LEFT (Arc)");
}

void moveRight(int speed) {
  // Arc turn: Left motor forward, right motor slower
  ledcWrite(leftChannel, speed);
  ledcWrite(rightChannel, speed / 3);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Robot: RIGHT (Arc)");
}

void rotateLeft(int speed) {
  // Spot turn: Left backward, Right forward
  ledcWrite(leftChannel, speed);
  ledcWrite(rightChannel, speed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Robot: ROTATE LEFT (Spot)");
}

void rotateRight(int speed) {
  // Spot turn: Left forward, Right backward
  ledcWrite(leftChannel, speed);
  ledcWrite(rightChannel, speed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  Serial.println("Robot: ROTATE RIGHT (Spot)");
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n--- ESP32 Robot Booting ---");

  // 1. Initialize Motor Pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  
  // 2. Setup PWM Channels (ESP32 Core 2.x API)
  ledcSetup(leftChannel, freq, resolution);
  ledcSetup(rightChannel, freq, resolution);
  ledcAttachPin(ENA, leftChannel);
  ledcAttachPin(ENB, rightChannel);

  // 3. Startup Motor Safety Stop
  stopMotors();

  // 4. Create WiFi Access Point
  Serial.print("Creating WiFi AP: ");
  Serial.println(ssid);
  WiFi.softAP(ssid, password);
  
  IPAddress IP = WiFi.softAPIP();
  Serial.print("Access Point IP address: ");
  Serial.println(IP);

  // 5. Setup Web Server Routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });

  server.on("/cmd", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("action")) {
      String action = request->getParam("action")->value();
      
      if (action == "speed" && request->hasParam("value")) {
        currentSpeed = request->getParam("value")->value().toInt();
        Serial.printf("Speed updated: %d\n", currentSpeed);
      } 
      else if (action == "forward")      moveForward(currentSpeed);
      else if (action == "backward")     moveBackward(currentSpeed);
      else if (action == "left")         moveLeft(currentSpeed);
      else if (action == "right")        moveRight(currentSpeed);
      else if (action == "rotate_left")  rotateLeft(currentSpeed);
      else if (action == "rotate_right") rotateRight(currentSpeed);
      else if (action == "stop")         stopMotors();
    }
    request->send(200, "text/plain", "OK");
  });

  // 6. Start Server
  server.begin();
  Serial.println("HTTP server started successfully!");
}

void loop() {
  // ESPAsyncWebServer handles requests autonomously in the background
  delay(10);
}
