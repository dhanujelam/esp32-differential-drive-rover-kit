// Credentials removed for public repo; see README / *.example.h

/*
  ============================================================
   WiFi RC Car Controller â ESP32 + L298N
  ============================================================
   Wiring (L298N â ESP32):
     IN1 â GPIO 27   (Left  motor forward)
     IN2 â GPIO 26   (Left  motor reverse)
     IN3 â GPIO 25   (Right motor forward)
     IN4 â GPIO 33   (Right motor reverse)
     ENA â GPIO 14   (Left  motor PWM speed)
     ENB â GPIO 12   (Right motor PWM speed)

   Power:
     L298N 12V â battery pack
     L298N 5V  â ESP32 VIN  (or use separate 5V reg)
     GND shared between ESP32, L298N, and battery

   Drive layout:
     Rear-wheel drive, dummy front axle
     FORWARD  â both motors forward
     REVERSE  â both motors reverse
     LEFT     â left motor OFF,  right motor forward
     RIGHT    â right motor OFF, left motor forward
     STOP     â all off
  ============================================================
*/

#include <WiFi.h>
#include <WebServer.h>

// ââ WiFi credentials âââââââââââââââââââââââââââââââââââââ
const char* SSID     = "YOUR_WIFI_SSID";
const char* PASSWORD = "YOUR_WIFI_PASSWORD";

// ââ L298N pin map âââââââââââââââââââââââââââââââââââââââââ
#define IN1 27   // Left  motor +
#define IN2 26   // Left  motor -
#define IN3 25   // Right motor +
#define IN4 33   // Right motor -
#define ENA 14   // Left  PWM (LEDC channel 0)
#define ENB 12   // Right PWM (LEDC channel 1)

// ââ PWM config ââââââââââââââââââââââââââââââââââââââââââââ
#define PWM_FREQ   1000
#define PWM_RES    8          // 8-bit â 0-255
#define CH_LEFT    0
#define CH_RIGHT   1

int motorSpeed = 200;         // Default speed (0-255)

WebServer server(80);

// ââ Motor helpers âââââââââââââââââââââââââââââââââââââââââ
void motorStop() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  ledcWrite(CH_LEFT,  0);
  ledcWrite(CH_RIGHT, 0);
}

void motorForward(int spd) {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  ledcWrite(CH_LEFT,  spd);
  ledcWrite(CH_RIGHT, spd);
}

void motorReverse(int spd) {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
  ledcWrite(CH_LEFT,  spd);
  ledcWrite(CH_RIGHT, spd);
}

void motorLeft(int spd) {
  // Left OFF, Right forward
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  ledcWrite(CH_LEFT,  0);
  ledcWrite(CH_RIGHT, spd);
}

void motorRight(int spd) {
  // Right OFF, Left forward
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);
  ledcWrite(CH_LEFT,  spd);
  ledcWrite(CH_RIGHT, 0);
}

// ââ Embedded HTML UI (served from ESP32) ââââââââââââââââââ
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
<title>WiFi Car</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Orbitron:wght@700;900&family=Share+Tech+Mono&display=swap');
  :root {
    --bg: #0a0a0f;
    --panel: #12121a;
    --border: #1e1e2e;
    --accent: #00f5d4;
    --accent2: #f72585;
    --warn: #ff9f1c;
    --text: #e0e0ff;
    --dim: #555577;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; -webkit-tap-highlight-color: transparent; }
  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'Share Tech Mono', monospace;
    min-height: 100vh;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 24px;
    padding: 20px;
    overflow: hidden;
  }
  body::before {
    content: '';
    position: fixed; inset: 0;
    background: radial-gradient(ellipse at 50% 0%, #00f5d415 0%, transparent 65%);
    pointer-events: none;
  }
  h1 {
    font-family: 'Orbitron', sans-serif;
    font-size: clamp(18px, 5vw, 28px);
    letter-spacing: 4px;
    color: var(--accent);
    text-shadow: 0 0 20px var(--accent);
  }
  .status-bar {
    font-size: 11px;
    color: var(--dim);
    letter-spacing: 2px;
    display: flex; gap: 20px; align-items: center;
  }
  .dot {
    width: 8px; height: 8px; border-radius: 50%;
    background: var(--accent);
    box-shadow: 0 0 8px var(--accent);
    animation: pulse 1.5s infinite;
  }
  @keyframes pulse { 0%,100%{opacity:1} 50%{opacity:.4} }

  /* Speed Slider */
  .speed-wrap {
    width: 100%; max-width: 320px;
    display: flex; flex-direction: column; gap: 6px;
  }
  .speed-label {
    display: flex; justify-content: space-between;
    font-size: 11px; color: var(--dim); letter-spacing: 2px;
  }
  input[type=range] {
    -webkit-appearance: none; width: 100%; height: 4px;
    background: var(--border); border-radius: 2px; outline: none;
  }
  input[type=range]::-webkit-slider-thumb {
    -webkit-appearance: none;
    width: 18px; height: 18px; border-radius: 50%;
    background: var(--accent);
    box-shadow: 0 0 10px var(--accent);
    cursor: pointer;
  }

  /* D-Pad */
  .dpad {
    display: grid;
    grid-template-columns: repeat(3, 80px);
    grid-template-rows: repeat(3, 80px);
    gap: 8px;
  }
  .btn {
    border: 1.5px solid var(--border);
    border-radius: 12px;
    background: var(--panel);
    color: var(--text);
    font-family: 'Orbitron', sans-serif;
    font-size: 10px;
    letter-spacing: 1px;
    cursor: pointer;
    display: flex; flex-direction: column;
    align-items: center; justify-content: center; gap: 4px;
    transition: all .1s;
    user-select: none;
    position: relative;
    overflow: hidden;
  }
  .btn svg { width: 28px; height: 28px; }
  .btn:active, .btn.active {
    background: #00f5d415;
    border-color: var(--accent);
    box-shadow: 0 0 20px #00f5d430, inset 0 0 10px #00f5d410;
    color: var(--accent);
  }
  .btn.stop:active, .btn.stop.active {
    background: #f7258515;
    border-color: var(--accent2);
    box-shadow: 0 0 20px #f7258530, inset 0 0 10px #f7258510;
    color: var(--accent2);
  }
  .btn.center { grid-column: 2; grid-row: 2; }
  .btn:nth-child(1) { grid-column: 2; grid-row: 1; }  /* forward */
  .btn:nth-child(2) { grid-column: 1; grid-row: 2; }  /* left */
  .btn:nth-child(3) { grid-column: 3; grid-row: 2; }  /* right */
  .btn:nth-child(4) { grid-column: 2; grid-row: 3; }  /* reverse */
  .btn:nth-child(5) { grid-column: 2; grid-row: 2; }  /* stop */

  .cmd-display {
    font-family: 'Orbitron', sans-serif;
    font-size: 13px;
    letter-spacing: 3px;
    color: var(--dim);
    height: 20px;
    transition: color .2s;
  }
  .cmd-display.active { color: var(--accent); text-shadow: 0 0 12px var(--accent); }

  /* Grid lines bg decoration */
  .grid-bg {
    position: fixed; inset: 0; pointer-events: none;
    background-image:
      linear-gradient(var(--border) 1px, transparent 1px),
      linear-gradient(90deg, var(--border) 1px, transparent 1px);
    background-size: 40px 40px;
    opacity: .3;
  }
</style>
</head>
<body>
<div class="grid-bg"></div>
<h1>&#9654; WIFI CAR</h1>
<div class="status-bar">
  <div class="dot"></div>
  <span>ESP32 CONNECTED</span>
  <span id="spd-label">SPD: 200</span>
</div>

<div class="speed-wrap">
  <div class="speed-label"><span>SPEED</span><span id="spd-val">200 / 255</span></div>
  <input type="range" id="speed" min="80" max="255" value="200">
</div>

<div class="dpad">
  <button class="btn" id="btn-fwd" ontouchstart="send('forward')" ontouchend="send('stop')" onmousedown="send('forward')" onmouseup="send('stop')">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><polyline points="18 15 12 9 6 15"/></svg>
    FWD
  </button>
  <button class="btn" id="btn-lft" ontouchstart="send('left')" ontouchend="send('stop')" onmousedown="send('left')" onmouseup="send('stop')">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><polyline points="15 18 9 12 15 6"/></svg>
    LEFT
  </button>
  <button class="btn" id="btn-rgt" ontouchstart="send('right')" ontouchend="send('stop')" onmousedown="send('right')" onmouseup="send('stop')">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><polyline points="9 18 15 12 9 6"/></svg>
    RIGHT
  </button>
  <button class="btn" id="btn-rev" ontouchstart="send('reverse')" ontouchend="send('stop')" onmousedown="send('reverse')" onmouseup="send('stop')">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><polyline points="6 9 12 15 18 9"/></svg>
    REV
  </button>
  <button class="btn stop" id="btn-stop" onclick="send('stop')">
    <svg viewBox="0 0 24 24" fill="currentColor"><rect x="6" y="6" width="12" height="12" rx="2"/></svg>
    STOP
  </button>
</div>

<div class="cmd-display" id="cmd">STANDBY</div>

<script>
  let currentSpeed = 200;
  const cmdEl = document.getElementById('cmd');

  document.getElementById('speed').addEventListener('input', function() {
    currentSpeed = this.value;
    document.getElementById('spd-val').textContent = currentSpeed + ' / 255';
    document.getElementById('spd-label').textContent = 'SPD: ' + currentSpeed;
  });

  function send(cmd) {
    cmdEl.textContent = cmd.toUpperCase();
    cmdEl.className = 'cmd-display active';
    if(cmd === 'stop') setTimeout(() => { cmdEl.textContent = 'STANDBY'; cmdEl.className = 'cmd-display'; }, 600);
    fetch('/cmd?action=' + cmd + '&speed=' + currentSpeed)
      .catch(() => { cmdEl.textContent = 'ERR'; });
  }

  // Keyboard support
  const keyMap = { ArrowUp:'forward', ArrowDown:'reverse', ArrowLeft:'left', ArrowRight:'right', ' ':'stop' };
  const held = new Set();
  document.addEventListener('keydown', e => {
    if(keyMap[e.key] && !held.has(e.key)) {
      held.add(e.key); send(keyMap[e.key]);
      e.preventDefault();
    }
  });
  document.addEventListener('keyup', e => {
    if(keyMap[e.key]) { held.delete(e.key); send('stop'); }
  });
</script>
</body>
</html>
)rawliteral";

// ââ Route handlers ââââââââââââââââââââââââââââââââââââââââ
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleCmd() {
  if (server.hasArg("speed")) {
    motorSpeed = constrain(server.arg("speed").toInt(), 0, 255);
  }
  String action = server.arg("action");

  if      (action == "forward") motorForward(motorSpeed);
  else if (action == "reverse") motorReverse(motorSpeed);
  else if (action == "left")    motorLeft(motorSpeed);
  else if (action == "right")   motorRight(motorSpeed);
  else                          motorStop();

  server.send(200, "text/plain", "OK:" + action);
}

// ââ Setup âââââââââââââââââââââââââââââââââââââââââââââââââ
void setup() {
  Serial.begin(115200);

  // Motor pins
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  // PWM channels
  ledcSetup(CH_LEFT,  PWM_FREQ, PWM_RES);
  ledcSetup(CH_RIGHT, PWM_FREQ, PWM_RES);
  ledcAttachPin(ENA, CH_LEFT);
  ledcAttachPin(ENB, CH_RIGHT);
  motorStop();

  // WiFi
  Serial.printf("\nConnecting to %s", SSID);
  WiFi.begin(SSID, PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.printf("\nConnected! Open http://%s in your browser\n",
                WiFi.localIP().toString().c_str());

  // Routes
  server.on("/",    handleRoot);
  server.on("/cmd", handleCmd);
  server.begin();
  Serial.println("Web server started.");
}

// ââ Loop ââââââââââââââââââââââââââââââââââââââââââââââââââ
void loop() {
  server.handleClient();
}
