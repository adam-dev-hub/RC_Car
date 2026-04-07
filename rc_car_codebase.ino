#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const char* ssid     = "ESP32_CAR";
const char* password = "12345678";

// ── Motor Pins ────────────────────────────────────────────
#define IN1 32
#define IN2 33
#define IN3 25
#define IN4 26
#define ENA 14
#define ENB 27

// ── OLED Pins & Config ────────────────────────────────────
#define OLED_SDA  23
#define OLED_SCL  13
#define SCREEN_W  128
#define SCREEN_H  64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

WebServer        server(80);
WebSocketsServer webSocket(81);

// ── Direction State ───────────────────────────────────────
String currentDirection = "STOP";

// ── OLED Helper ───────────────────────────────────────────
void updateOLED(const String& dir) {
  display.clearDisplay();

  int cx = 32;
  int cy = 55;

  if (dir == "FORWARD") {
    display.drawLine(cx, cy - 20, cx,      cy + 10, WHITE);
    display.drawLine(cx, cy - 20, cx - 10, cy - 5,  WHITE);
    display.drawLine(cx, cy - 20, cx + 10, cy - 5,  WHITE);
  } else if (dir == "BACKWARD") {
    display.drawLine(cx, cy + 20, cx,      cy - 10, WHITE);
    display.drawLine(cx, cy + 20, cx - 10, cy + 5,  WHITE);
    display.drawLine(cx, cy + 20, cx + 10, cy + 5,  WHITE);
  } else if (dir == "LEFT") {
    display.drawLine(cx - 20, cy, cx + 10, cy,      WHITE);
    display.drawLine(cx - 20, cy, cx - 5,  cy - 10, WHITE);
    display.drawLine(cx - 20, cy, cx - 5,  cy + 10, WHITE);
  } else if (dir == "RIGHT") {
    display.drawLine(cx + 20, cy, cx - 10, cy,      WHITE);
    display.drawLine(cx + 20, cy, cx + 5,  cy - 10, WHITE);
    display.drawLine(cx + 20, cy, cx + 5,  cy + 10, WHITE);
  } else {
    display.drawLine(cx - 10, cy - 10, cx + 10, cy + 10, WHITE);
    display.drawLine(cx + 10, cy - 10, cx - 10, cy + 10, WHITE);
  }

  display.setTextSize(2);
  display.setTextColor(WHITE);
  int textX = cx - (dir.length() * 12) / 2;
  if (textX < 0) textX = 0;
  display.setCursor(textX, cy + 30);
  display.print(dir);

  display.display();
}

// ── Direction Logic ───────────────────────────────────────
String calcDirection(int x, int y) {
  bool hasFwd  = (y >  15);
  bool hasBwd  = (y < -15);
  bool hasLeft = (x < -15);
  bool hasRgt  = (x >  15);

  if (!hasFwd && !hasBwd && !hasLeft && !hasRgt) return "STOP";

  if (abs(y) >= abs(x)) {
    return hasFwd ? "FORWARD" : "BACKWARD";
  } else {
    return hasLeft ? "LEFT" : "RIGHT";
  }
}

// ── Motors ────────────────────────────────────────────────
void motorA(int spd) {
  if      (spd > 0) { digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); }
  else if (spd < 0) { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  }
  else              { digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW);  }
  ledcWrite(ENA, constrain(abs(spd), 0, 255));
}

void motorB(int spd) {
  if      (spd > 0) { digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); }
  else if (spd < 0) { digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  }
  else              { digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);  }
  ledcWrite(ENB, constrain(abs(spd), 0, 255));
}

// ── WebSocket ─────────────────────────────────────────────
void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_DISCONNECTED) {
    motorA(0); motorB(0);
    currentDirection = "STOP";
    updateOLED(currentDirection);
  }
  if (type == WStype_TEXT) {
    String msg = String((char*)payload);
    int comma = msg.indexOf(',');
    if (comma < 0) return;

    int x = msg.substring(0, comma).toInt();
    int y = msg.substring(comma + 1).toInt();

    if (abs(x) < 8) x = 0;
    if (abs(y) < 8) y = 0;

    int fwd  = map(y, -100, 100, -255, 255);
    int turn = map(x, -100, 100, -255, 255);

    int left  = constrain(fwd + turn, -255, 255);
    int right = constrain(fwd - turn, -255, 255);

    motorA(left);
    motorB(right);

    String dir = calcDirection(x, y);
    if (dir != currentDirection) {
      currentDirection = dir;
      updateOLED(currentDirection);
    }

    Serial.printf("x=%d y=%d  L=%d R=%d  dir=%s\n", x, y, left, right, dir.c_str());
  }
}

// ── HTML ──────────────────────────────────────────────────
const char* html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 CAR</title>
<style>
  * { box-sizing:border-box; margin:0; padding:0; }
  body {
    background:#111; color:#fff; font-family:sans-serif;
    display:flex; flex-direction:column; align-items:center;
    justify-content:center; height:100vh; gap:16px;
    user-select:none; -webkit-user-select:none;
  }
  h2 { color:#ff4081; letter-spacing:3px; font-size:1.2rem; }
  #arena {
    width:260px; height:260px;
    background:#1a1a1a; border:2px solid #333; border-radius:50%;
    position:relative; touch-action:none;
  }
  #knob {
    width:90px; height:90px;
    background:radial-gradient(circle at 35% 35%, #ff6090, #b71c1c);
    border-radius:50%; position:absolute;
    top:85px; left:85px;
    box-shadow:0 0 24px #ff408199;
  }
  #ws  { font-size:.85rem; color:#666; }
  #dbg { font-size:.75rem; color:#444; }
</style>
</head>
<body>
<h2>ESP32 PRO CAR</h2>
<div id="arena"><div id="knob"></div></div>
<p id="ws">Connecting…</p>
<p id="dbg">x:0 y:0</p>
<script>
const ws    = new WebSocket('ws://' + location.hostname + ':81/');
const arena = document.getElementById('arena');
const knob  = document.getElementById('knob');
const wsSt  = document.getElementById('ws');
const dbg   = document.getElementById('dbg');

ws.onopen  = () => { wsSt.textContent = ' Connected';    wsSt.style.color='#4caf50'; };
ws.onclose = () => { wsSt.textContent = ' Disconnected'; wsSt.style.color='#f44336'; };

const RADIUS = 85;
const CX = 130, CY = 130;
let active = false;

function clamp(v, mn, mx) { return Math.max(mn, Math.min(mx, v)); }

function move(cx, cy) {
  const rect = arena.getBoundingClientRect();
  let dx = cx - rect.left - CX;
  let dy = cy - rect.top  - CY;
  const dist = Math.sqrt(dx*dx + dy*dy);
  if (dist > RADIUS) { dx = dx/dist*RADIUS; dy = dy/dist*RADIUS; }

  knob.style.left = (dx + CX - 45) + 'px';
  knob.style.top  = (dy + CY - 45) + 'px';

  const px = Math.round(clamp(dx / RADIUS * 100, -100, 100));
  const py = Math.round(clamp(dy / RADIUS * 100, -100, 100));

  dbg.textContent = 'x:' + px + ' y:' + (-py);
  if (ws.readyState === 1) ws.send(px + ',' + (-py));
}

function reset() {
  knob.style.left = '85px';
  knob.style.top  = '85px';
  dbg.textContent = 'x:0 y:0';
  if (ws.readyState === 1) ws.send('0,0');
  active = false;
}

arena.addEventListener('touchstart',  e => { e.preventDefault(); active=true; move(e.touches[0].clientX, e.touches[0].clientY); }, {passive:false});
arena.addEventListener('touchmove',   e => { e.preventDefault(); if(active) move(e.touches[0].clientX, e.touches[0].clientY); },  {passive:false});
arena.addEventListener('touchend',    e => { e.preventDefault(); reset(); }, {passive:false});
arena.addEventListener('touchcancel', e => { e.preventDefault(); reset(); }, {passive:false});

arena.addEventListener('mousedown',   e => { active=true; move(e.clientX, e.clientY); });
window.addEventListener('mousemove',  e => { if(active) move(e.clientX, e.clientY); });
window.addEventListener('mouseup',    ()=> { if(active) reset(); });
</script>
</body>
</html>
)rawliteral";

// ── Setup ─────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  // Motor pins
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  ledcAttach(ENA, 1000, 8);
  ledcAttach(ENB, 1000, 8);
  motorA(0); motorB(0);

  // WiFi first — always starts regardless of OLED
  WiFi.softAP(ssid, password);
  Serial.print("IP: "); Serial.println(WiFi.softAPIP());
  server.on("/", []() { server.send(200, "text/html", html); });
  server.begin();
  Serial.println("HTTP :80 ready");
  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);
  Serial.println("WS   :81 ready");

  // I2C scanner
  Wire.begin(OLED_SDA, OLED_SCL);
  Serial.println("Scanning I2C bus...");
  int devicesFound = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte error = Wire.endTransmission();
    if (error == 0) {
      Serial.printf("  Device found at 0x%02X\n", addr);
      devicesFound++;
    } else if (error == 4) {
      Serial.printf("  Unknown error at 0x%02X\n", addr);
    }
  }
  if (devicesFound == 0) Serial.println("  No I2C devices found!");
  else Serial.printf("  Total: %d device(s)\n", devicesFound);

  // OLED init
  Serial.println("Initializing OLED...");
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("  OLED FAILED — check wiring, address, and pins");
  } else {
    Serial.println("  OLED OK");
    display.setRotation(1);   // 1 = 90° clockwise
    display.clearDisplay();
    display.display();
    updateOLED("STOP");
  }
}

// ── Loop ──────────────────────────────────────────────────
void loop() {
  server.handleClient();
  webSocket.loop();
}
