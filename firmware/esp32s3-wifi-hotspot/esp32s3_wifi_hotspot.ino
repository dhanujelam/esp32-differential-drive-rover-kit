// Credentials removed for public repo; see README / *.example.h

// ============================================================
//  Robot Car â WiFi Hotspot Dashboard Controller
//  ESP32-S3 DevKitC-1
//  Motors  : GPIO4=IN1, GPIO5=IN2, GPIO6=IN3, GPIO7=IN4
//            GPIO10=ENA (PWM), GPIO11=ENB (PWM)
//  Access  : Connect phone/laptop to WiFi "RobotCar"
//            Open browser â http://192.168.4.1
// ============================================================

#include <WiFi.h>
#include <WebServer.h>

// --- WiFi Hotspot Credentials ---
const char* AP_SSID = "YOUR_WIFI_SSID";
const char* AP_PASS = "YOUR_WIFI_PASSWORD";   // min 8 chars, change if you want

// --- Motor Pins ---
#define IN1 4
#define IN2 5
#define IN3 6
#define IN4 7
#define ENA 10
#define ENB 11

// --- LEDC PWM ---
#define PWM_FREQ       1000
#define PWM_RESOLUTION 8
#define CHANNEL_A      0
#define CHANNEL_B      1

// --- State ---
int  motorSpeed = 200;   // 0â255, default 200
String currentCmd = "stop";

WebServer server(80);

// ============================================================
//  HTML DASHBOARD (stored in flash)
// ============================================================
const char DASHBOARD[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
<title>RobotCar</title>
<style>
@import url('https://fonts.googleapis.com/css2?family=Orbitron:wght@400;700;900&family=Rajdhani:wght@300;400;600&display=swap');

:root {
  --bg:       #080c10;
  --surface:  #0d1520;
  --border:   #1a2a3a;
  --accent:   #00d4ff;
  --accent2:  #00ff88;
  --danger:   #ff4444;
  --text:     #c8dce8;
  --dim:      #3a5060;
  --glow:     0 0 20px rgba(0,212,255,0.4);
  --glow2:    0 0 20px rgba(0,255,136,0.4);
}

* { box-sizing: border-box; margin: 0; padding: 0; -webkit-tap-highlight-color: transparent; }

body {
  background: var(--bg);
  color: var(--text);
  font-family: 'Rajdhani', sans-serif;
  min-height: 100vh;
  overflow-x: hidden;
  user-select: none;
}

/* animated grid background */
body::before {
  content: '';
  position: fixed;
  inset: 0;
  background-image:
    linear-gradient(rgba(0,212,255,0.04) 1px, transparent 1px),
    linear-gradient(90deg, rgba(0,212,255,0.04) 1px, transparent 1px);
  background-size: 40px 40px;
  pointer-events: none;
  z-index: 0;
}

.wrap { position: relative; z-index: 1; padding: 16px; max-width: 480px; margin: 0 auto; }

/* Header */
.header {
  display: flex; align-items: center; justify-content: space-between;
  margin-bottom: 20px; padding-bottom: 14px;
  border-bottom: 1px solid var(--border);
}
.logo {
  font-family: 'Orbitron', monospace;
  font-size: 22px; font-weight: 900;
  color: var(--accent);
  text-shadow: var(--glow);
  letter-spacing: 2px;
}
.logo span { color: var(--accent2); }

.status-dot {
  width: 10px; height: 10px; border-radius: 50%;
  background: var(--accent2);
  box-shadow: 0 0 10px var(--accent2);
  animation: pulse 2s infinite;
}
@keyframes pulse {
  0%,100% { opacity: 1; transform: scale(1); }
  50%      { opacity: 0.5; transform: scale(0.8); }
}
.status-wrap { display: flex; align-items: center; gap: 8px; font-size: 13px; color: var(--dim); }

/* Cards */
.card {
  background: var(--surface);
  border: 1px solid var(--border);
  border-radius: 12px;
  padding: 16px;
  margin-bottom: 14px;
}
.card-title {
  font-family: 'Orbitron', monospace;
  font-size: 10px; letter-spacing: 2px;
  color: var(--dim); text-transform: uppercase;
  margin-bottom: 14px;
}

/* Direction pad */
.dpad {
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  grid-template-rows: repeat(3, 1fr);
  gap: 8px;
  max-width: 220px;
  margin: 0 auto;
}

.btn {
  background: #0d1a24;
  border: 1px solid var(--border);
  border-radius: 10px;
  color: var(--text);
  font-family: 'Orbitron', monospace;
  font-size: 18px;
  height: 68px;
  cursor: pointer;
  display: flex; align-items: center; justify-content: center;
  transition: all 0.1s;
  position: relative;
  overflow: hidden;
  -webkit-tap-highlight-color: transparent;
  touch-action: manipulation;
}

.btn::after {
  content: '';
  position: absolute; inset: 0;
  background: var(--accent);
  opacity: 0;
  border-radius: 10px;
  transition: opacity 0.1s;
}

.btn:active::after, .btn.active::after { opacity: 0.15; }
.btn:active, .btn.active {
  border-color: var(--accent);
  box-shadow: var(--glow), inset 0 0 20px rgba(0,212,255,0.1);
  transform: scale(0.96);
  color: var(--accent);
}

.btn.stop-btn {
  background: #1a0d0d;
  border-color: #3a1a1a;
  font-size: 12px;
  letter-spacing: 1px;
}
.btn.stop-btn:active, .btn.stop-btn.active {
  border-color: var(--danger);
  box-shadow: 0 0 20px rgba(255,68,68,0.4), inset 0 0 20px rgba(255,68,68,0.1);
  color: var(--danger);
}
.btn.stop-btn::after { background: var(--danger); }

.btn-empty { background: transparent; border: none; cursor: default; }
.btn-empty:active { transform: none; box-shadow: none; border: none; }

/* Speed slider */
.speed-wrap { padding: 4px 0; }
.speed-row { display: flex; justify-content: space-between; align-items: center; margin-bottom: 10px; }
.speed-val {
  font-family: 'Orbitron', monospace;
  font-size: 22px; font-weight: 700;
  color: var(--accent);
  text-shadow: var(--glow);
}
.speed-pct { font-size: 13px; color: var(--dim); }

input[type=range] {
  -webkit-appearance: none;
  width: 100%; height: 6px;
  background: var(--border);
  border-radius: 3px;
  outline: none;
}
input[type=range]::-webkit-slider-thumb {
  -webkit-appearance: none;
  width: 22px; height: 22px;
  border-radius: 50%;
  background: var(--accent);
  box-shadow: var(--glow);
  cursor: pointer;
  border: 2px solid var(--bg);
}
input[type=range]::-webkit-slider-runnable-track {
  background: linear-gradient(to right, var(--accent) 0%, var(--accent) var(--pct, 78%), var(--border) var(--pct, 78%));
  border-radius: 3px;
  height: 6px;
}

/* Current command display */
.cmd-display {
  display: flex; align-items: center; justify-content: center;
  gap: 10px;
  padding: 12px;
  background: #050a0f;
  border: 1px solid var(--border);
  border-radius: 8px;
  margin-bottom: 14px;
}
.cmd-icon { font-size: 24px; }
.cmd-text {
  font-family: 'Orbitron', monospace;
  font-size: 14px; letter-spacing: 2px;
  color: var(--accent2);
  text-shadow: var(--glow2);
  min-width: 100px;
}

/* Keyboard hint */
.hint {
  text-align: center; font-size: 12px;
  color: var(--dim); letter-spacing: 1px;
  margin-top: 4px;
}
.key {
  display: inline-block;
  background: var(--surface);
  border: 1px solid var(--border);
  border-radius: 4px;
  padding: 1px 6px;
  font-family: 'Orbitron', monospace;
  font-size: 10px;
  color: var(--text);
}

/* IP badge */
.ip-badge {
  text-align: center;
  font-family: 'Orbitron', monospace;
  font-size: 11px; letter-spacing: 1px;
  color: var(--dim);
  margin-top: 16px;
  padding-top: 14px;
  border-top: 1px solid var(--border);
}
.ip-badge span { color: var(--accent); }
</style>
</head>
<body>
<div class="wrap">

  <!-- Header -->
  <div class="header">
    <div class="logo">ROBOT<span>CAR</span></div>
    <div class="status-wrap">
      <div class="status-dot"></div>
      <span id="status-txt">CONNECTED</span>
    </div>
  </div>

  <!-- Current command -->
  <div class="cmd-display">
    <div class="cmd-icon" id="cmd-icon">â¹</div>
    <div class="cmd-text" id="cmd-text">STOPPED</div>
  </div>

  <!-- D-Pad -->
  <div class="card">
    <div class="card-title">Direction Control</div>
    <div class="dpad">
      <div class="btn-empty"></div>
      <button class="btn" id="btn-fwd"   ontouchstart="press('forward')"  ontouchend="press('stop')"
              onmousedown="press('forward')"  onmouseup="press('stop')">â²</button>
      <div class="btn-empty"></div>

      <button class="btn" id="btn-left"  ontouchstart="press('left')"     ontouchend="press('stop')"
              onmousedown="press('left')"     onmouseup="press('stop')">â</button>
      <button class="btn stop-btn" id="btn-stop" onclick="press('stop')">STOP</button>
      <button class="btn" id="btn-right" ontouchstart="press('right')"    ontouchend="press('stop')"
              onmousedown="press('right')"    onmouseup="press('stop')">â¶</button>

      <div class="btn-empty"></div>
      <button class="btn" id="btn-back"  ontouchstart="press('backward')" ontouchend="press('stop')"
              onmousedown="press('backward')" onmouseup="press('stop')">â¼</button>
      <div class="btn-empty"></div>
    </div>
  </div>

  <!-- Speed -->
  <div class="card">
    <div class="card-title">Speed Control</div>
    <div class="speed-wrap">
      <div class="speed-row">
        <span class="speed-val" id="spd-val">200</span>
        <span class="speed-pct" id="spd-pct">78%</span>
      </div>
      <input type="range" id="speed-slider" min="0" max="255" value="200"
             oninput="updateSpeed(this.value)" onchange="sendSpeed(this.value)">
    </div>
  </div>

  <div class="hint">
    <span class="key">W</span> <span class="key">A</span> <span class="key">S</span> <span class="key">D</span>
    &nbsp;or arrow keys on keyboard
  </div>

  <div class="ip-badge">
    http://<span>192.168.4.1</span> &nbsp;Â·&nbsp; SSID: <span>RobotCar</span>
  </div>

</div>

<script>
const cmdMeta = {
  forward:  { icon: 'â²', text: 'FORWARD'  },
  backward: { icon: 'â¼', text: 'BACKWARD' },
  left:     { icon: 'â', text: 'LEFT'     },
  right:    { icon: 'â¶', text: 'RIGHT'    },
  stop:     { icon: 'â¹', text: 'STOPPED'  },
};

const btnMap = {
  forward:  'btn-fwd',
  backward: 'btn-back',
  left:     'btn-left',
  right:    'btn-right',
  stop:     'btn-stop',
};

let lastCmd = '';
let sending  = false;

function press(cmd) {
  if (cmd === lastCmd) return;
  lastCmd = cmd;

  // Update UI immediately
  document.getElementById('cmd-icon').textContent = cmdMeta[cmd].icon;
  document.getElementById('cmd-text').textContent  = cmdMeta[cmd].text;

  // Highlight active button
  Object.keys(btnMap).forEach(k => {
    const el = document.getElementById(btnMap[k]);
    if (el) el.classList.toggle('active', k === cmd);
  });

  sendCmd(cmd);
}

function sendCmd(cmd) {
  if (sending) return;
  sending = true;
  fetch('/cmd?action=' + cmd)
    .catch(() => {})
    .finally(() => { sending = false; });
}

function updateSpeed(val) {
  document.getElementById('spd-val').textContent = val;
  document.getElementById('spd-pct').textContent = Math.round(val / 255 * 100) + '%';
  // update slider track fill
  const pct = (val / 255 * 100).toFixed(1) + '%';
  document.getElementById('speed-slider').style.setProperty('--pct', pct);
}

function sendSpeed(val) {
  fetch('/speed?val=' + val).catch(() => {});
}

// Keyboard support
const keyMap = {
  ArrowUp:    'forward',  w: 'forward',
  ArrowDown:  'backward', s: 'backward',
  ArrowLeft:  'left',     a: 'left',
  ArrowRight: 'right',    d: 'right',
  ' ':        'stop',
};
const keysDown = new Set();

document.addEventListener('keydown', e => {
  if (keysDown.has(e.key)) return;
  keysDown.add(e.key);
  const cmd = keyMap[e.key];
  if (cmd) { e.preventDefault(); press(cmd); }
});

document.addEventListener('keyup', e => {
  keysDown.delete(e.key);
  const cmd = keyMap[e.key];
  if (cmd && cmd !== 'stop') press('stop');
});

// Init slider track
updateSpeed(200);
</script>
</body>
</html>
)rawhtml";

// ============================================================
//  MOTOR FUNCTIONS
// ============================================================
void motorA(bool fwd, int spd) {
  digitalWrite(IN1, fwd ? HIGH : LOW);
  digitalWrite(IN2, fwd ? LOW  : HIGH);
  ledcWrite(CHANNEL_A, spd);
}

void motorB(bool fwd, int spd) {
  digitalWrite(IN3, fwd ? HIGH : LOW);
  digitalWrite(IN4, fwd ? LOW  : HIGH);
  ledcWrite(CHANNEL_B, spd);
}

void stopMotors() {
  ledcWrite(CHANNEL_A, 0);
  ledcWrite(CHANNEL_B, 0);
}

void moveForward()  { motorA(true,  motorSpeed); motorB(true,  motorSpeed); }
void moveBackward() { motorA(false, motorSpeed); motorB(false, motorSpeed); }
void turnLeft()     { motorA(false, motorSpeed); motorB(true,  motorSpeed); }
void turnRight()    { motorA(true,  motorSpeed); motorB(false, motorSpeed); }

// ============================================================
//  HTTP HANDLERS
// ============================================================
void handleRoot() {
  server.send_P(200, "text/html", DASHBOARD);
}

void handleCmd() {
  if (!server.hasArg("action")) { server.send(400, "text/plain", "missing action"); return; }
  String action = server.arg("action");
  currentCmd = action;

  if      (action == "forward")  moveForward();
  else if (action == "backward") moveBackward();
  else if (action == "left")     turnLeft();
  else if (action == "right")    turnRight();
  else                           stopMotors();

  server.send(200, "text/plain", "OK");
  Serial.println("CMD: " + action + " | Speed: " + String(motorSpeed));
}

void handleSpeed() {
  if (!server.hasArg("val")) { server.send(400, "text/plain", "missing val"); return; }
  motorSpeed = constrain(server.arg("val").toInt(), 0, 255);
  // apply immediately if moving
  if      (currentCmd == "forward")  moveForward();
  else if (currentCmd == "backward") moveBackward();
  else if (currentCmd == "left")     turnLeft();
  else if (currentCmd == "right")    turnRight();
  server.send(200, "text/plain", "OK");
  Serial.println("SPEED: " + String(motorSpeed));
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(1000);

  // Motor pins
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  ledcSetup(CHANNEL_A, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(CHANNEL_B, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(ENA, CHANNEL_A);
  ledcAttachPin(ENB, CHANNEL_B);
  stopMotors();

  // WiFi Access Point
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress ip = WiFi.softAPIP();
  Serial.println("=== RobotCar WiFi Started ===");
  Serial.print("SSID     : "); Serial.println(AP_SSID);
  Serial.print("Password : "); Serial.println(AP_PASS);
  Serial.print("IP       : "); Serial.println(ip);
  Serial.println("Open browser â http://192.168.4.1");

  // Routes
  server.on("/",      handleRoot);
  server.on("/cmd",   handleCmd);
  server.on("/speed", handleSpeed);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println("Web server started. Ready.");
}

// ============================================================
//  LOOP
// ============================================================
void loop() {
  server.handleClient();
}
