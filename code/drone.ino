#include <WiFi.h>
#include <WebServer.h>

// --- Wi-Fi Access Point Credentials ---
const char* AP_SSID = "ESP32-Drone-Tester";
const char* AP_PASS = "12345678"; // Minimum 8 characters

// --- Pin Definitions ---
const int MOTOR_PINS[4] = {16, 17, 18, 19}; // GPIO 16 (M1), 17 (M2), 18 (M3), 19 (M4)

// --- PWM Settings for Standard ESCs (50 Hz Servo Signal) ---
const int PWM_FREQ = 50;     // 50 Hz = 20ms period
const int PWM_RES  = 16;     // 16-bit resolution (0 to 65535)

// Current pulse width in microseconds for each motor (1000us = Off, 2000us = Full)
int motorPulses[4] = {1000, 1000, 1000, 1000};

WebServer server(80);

// Converts pulse width in microseconds (1000 - 2000 us) to a 16-bit PWM duty cycle value
uint32_t usToDuty(int us) {
  return (uint32_t)((us / 20000.0) * 65535.0);
}

// Set PWM output for a specific motor index (0 to 3)
void setMotorPWM(int index, int pulseUs) {
  pulseUs = constrain(pulseUs, 1000, 2000);
  motorPulses[index] = pulseUs;
  // ESP32 Core v3.x takes the GPIO pin directly
  ledcWrite(MOTOR_PINS[index], usToDuty(pulseUs));
}

// Set all motors to the same throttle
void setAllMotors(int pulseUs) {
  for (int i = 0; i < 4; i++) {
    setMotorPWM(i, pulseUs);
  }
}

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Drone Hardware Tester</title>
  <style>
    :root {
      --bg: #0f172a;
      --card: #1e293b;
      --accent: #38bdf8;
      --danger: #ef4444;
      --text: #f8fafc;
      --text-muted: #94a3b8;
    }
    body {
      font-family: system-ui, -apple-system, sans-serif;
      background-color: var(--bg);
      color: var(--text);
      margin: 0;
      padding: 16px;
      display: flex;
      flex-direction: column;
      align-items: center;
    }
    h1 { font-size: 1.4rem; margin-bottom: 4px; color: var(--accent); }
    p.subtitle { color: var(--text-muted); font-size: 0.85rem; margin-top: 0; margin-bottom: 16px; }
    
    .grid {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 12px;
      width: 100%;
      max-width: 480px;
    }
    .card {
      background: var(--card);
      border-radius: 12px;
      padding: 12px;
      box-shadow: 0 4px 6px -1px rgba(0,0,0,0.3);
      display: flex;
      flex-direction: column;
      align-items: center;
    }
    .card-header {
      display: flex;
      justify-content: space-between;
      width: 100%;
      font-weight: 600;
      font-size: 0.9rem;
      margin-bottom: 8px;
    }
    .pin-label { color: var(--text-muted); font-size: 0.75rem; }
    
    input[type=range] {
      width: 100%;
      accent-color: var(--accent);
      margin: 12px 0;
    }
    .val-display {
      font-family: monospace;
      font-weight: bold;
      font-size: 1.1rem;
      color: var(--accent);
    }
    .unit { font-size: 0.75rem; color: var(--text-muted); }

    .action-container {
      width: 100%;
      max-width: 480px;
      margin-top: 16px;
      display: flex;
      flex-direction: column;
      gap: 10px;
    }
    button {
      border: none;
      border-radius: 8px;
      padding: 14px;
      font-size: 1rem;
      font-weight: bold;
      cursor: pointer;
      transition: opacity 0.2s;
    }
    button:active { opacity: 0.7; }
    .btn-play { background: #10b981; color: white; }
    .btn-stop { background: var(--danger); color: white; font-size: 1.1rem; }
    .status-bar {
      margin-top: 12px;
      font-size: 0.85rem;
      color: var(--text-muted);
    }
  </style>
</head>
<body>

  <h1>ESP32 Quad Motor Tester</h1>
  <p class="subtitle">Validate 2204 Motors & ESC Channels</p>

  <div class="grid">
    <div class="card">
      <div class="card-header"><span>Motor 1</span><span class="pin-label">GPIO 16</span></div>
      <input type="range" id="m0" min="1000" max="2000" value="1000" oninput="sendThrottle(0, this.value)">
      <div class="val-display"><span id="v0">1000</span> <span class="unit">µs</span></div>
    </div>
    
    <div class="card">
      <div class="card-header"><span>Motor 2</span><span class="pin-label">GPIO 17</span></div>
      <input type="range" id="m1" min="1000" max="2000" value="1000" oninput="sendThrottle(1, this.value)">
      <div class="val-display"><span id="v1">1000</span> <span class="unit">µs</span></div>
    </div>

    <div class="card">
      <div class="card-header"><span>Motor 3</span><span class="pin-label">GPIO 18</span></div>
      <input type="range" id="m2" min="1000" max="2000" value="1000" oninput="sendThrottle(2, this.value)">
      <div class="val-display"><span id="v2">1000</span> <span class="unit">µs</span></div>
    </div>

    <div class="card">
      <div class="card-header"><span>Motor 4</span><span class="pin-label">GPIO 19</span></div>
      <input type="range" id="m3" min="1000" max="2000" value="1000" oninput="sendThrottle(3, this.value)">
      <div class="val-display"><span id="v3">1000</span> <span class="unit">µs</span></div>
    </div>
  </div>

  <div class="action-container">
    <button class="btn-play" onclick="triggerPlayRoutine()">▶ PLAY TEST ROUTINE (All Motors)</button>
    <button class="btn-stop" onclick="emergencyStop()">⛔ EMERGENCY STOP ALL</button>
  </div>

  <div id="status" class="status-bar">System Ready. Select a slider or press Play.</div>

  <script>
    let sendTimeout = null;

    function updateDisplay(id, val) {
      document.getElementById('m' + id).value = val;
      document.getElementById('v' + id).innerText = val;
    }

    function sendThrottle(motorIndex, val) {
      document.getElementById('v' + motorIndex).innerText = val;
      // Debounce requests slightly to prevent over-saturating network
      clearTimeout(sendTimeout);
      sendTimeout = setTimeout(() => {
        fetch(`/set?m=${motorIndex}&v=${val}`)
          .then(r => r.text())
          .then(txt => document.getElementById('status').innerText = txt);
      }, 30);
    }

    function triggerPlayRoutine() {
      document.getElementById('status').innerText = 'Running automated motor test routine...';
      fetch('/play')
        .then(r => r.text())
        .then(txt => {
          document.getElementById('status').innerText = txt;
          // Refresh slider displays to 1000us after test completes
          for(let i=0; i<4; i++) updateDisplay(i, 1000);
        });
    }

    function emergencyStop() {
      for(let i=0; i<4; i++) updateDisplay(i, 1000);
      fetch('/stop')
        .then(r => r.text())
        .then(txt => document.getElementById('status').innerText = 'EMERGENCY STOP ACTIVATED');
    }
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleSetThrottle() {
  if (server.hasArg("m") && server.hasArg("v")) {
    int m = server.arg("m").toInt();
    int v = server.arg("v").toInt();
    if (m >= 0 && m < 4) {
      setMotorPWM(m, v);
      String resp = "Motor " + String(m + 1) + " set to " + String(v) + " us";
      server.send(200, "text/plain", resp);
      return;
    }
  }
  server.send(400, "text/plain", "Invalid Arguments");
}

void handleEmergencyStop() {
  setAllMotors(1000);
  server.send(200, "text/plain", "All motors stopped.");
}

// Automated "PLAY" test sequence to verify spin-up on all 4 channels
void handlePlayRoutine() {
  server.send(200, "text/plain", "Test sequence running...");
  
  // 1. Ramp all motors up smoothly to 20% throttle (1200 us)
  for (int pwm = 1000; pwm <= 1200; pwm += 5) {
    setAllMotors(pwm);
    delay(30);
  }
  
  delay(1500); // Hold at 20% power for 1.5s
  
  // 2. Ramp back down to idle (1000 us)
  for (int pwm = 1200; pwm >= 1000; pwm -= 10) {
    setAllMotors(pwm);
    delay(20);
  }
  
  setAllMotors(1000);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- ESP32 Quad Motor Web Tester ---");

  // 1. Setup hardware PWM channels (Updated for ESP32 Arduino Core v3.x)
  for (int i = 0; i < 4; i++) {
    ledcAttach(MOTOR_PINS[i], PWM_FREQ, PWM_RES);
  }

  // 2. Send initial idle signal (1000us) to arm ESCs
  setAllMotors(1000);
  Serial.println("Initial 1000us signal active. Power on ESC now.");

  // 3. Start Soft Access Point
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress IP = WiFi.softAPIP();
  
  Serial.print("Access Point Created: ");
  Serial.println(AP_SSID);
  Serial.print("Connect to Wi-Fi and open browser at IP: ");
  Serial.println(IP); // Usually 192.168.4.1

  // 4. Attach HTTP endpoints
  server.on("/", HTTP_GET, handleRoot);
  server.on("/set", HTTP_GET, handleSetThrottle);
  server.on("/stop", HTTP_GET, handleEmergencyStop);
  server.on("/play", HTTP_GET, handlePlayRoutine);

  server.begin();
  Serial.println("HTTP Web Server Started.");
}

void loop() {
  server.handleClient();
}