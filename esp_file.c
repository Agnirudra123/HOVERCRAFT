#include <WiFi.h>
#include <WebSocketsServer.h>
#include <ESPmDNS.h>
#include "esp_wifi.h"
#include "esp_system.h"

const char* WIFI_SSID = "hovercraft";
const char* WIFI_PASS = "12345678";
const IPAddress STATIC_IP(192, 168, 137, 169);
const IPAddress GATEWAY(192, 168, 137, 1);
const IPAddress SUBNET(255, 255, 255, 0);

#define PIN_ESC 0
#define PIN_ENA 1
#define PIN_IN1 2
#define PIN_IN2 3
#define PIN_ENB 4
#define PIN_IN3 5
#define PIN_IN4 6

const bool LEFT_INVERT  = true;
const bool RIGHT_INVERT = true;

const float L298_DROP   = 1.4f;
const float MAX_MOTOR_V = 5.0f;
const unsigned long FAILSAFE_MS = 3000;
const float FAILSAFE_LIFT = 25.0f;
const unsigned long LIFT_HOLD_MS = 60000;
const bool LOW_LATENCY = true;
const wifi_power_t TX_POWER = WIFI_POWER_15dBm;

const int ESC_FREQ = 50,   ESC_RES = 14;
const int MOT_FREQ = 2000, MOT_RES = 10;

bool  liftOn  = false;
float liftPct = 0;
float joyX = 0, joyY = 0;
float outL = 0, outR = 0;
float vmax = 3.0f;
float vbat = 8.0f;
int   lastTs = 0;
int   activeNum = -1;

bool tripped = false;
bool liftTimedOut = false;
unsigned long lastSeen = 0, lastWifiTry = 0, lastTele = 0, lostAt = 0;

WebSocketsServer ws(81);

const char* resetWhy() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "POWER-ON";
    case ESP_RST_SW:       return "SOFTWARE";
    case ESP_RST_PANIC:    return "CRASH";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "WATCHDOG";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    default:               return "OTHER";
  }
}

void wifiConnect() {
  WiFi.config(STATIC_IP, GATEWAY, SUBNET, GATEWAY);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  WiFi.setTxPower(TX_POWER);
  if (LOW_LATENCY) WiFi.setSleep(false);
}

void escWriteUs(int us) {
  ledcWrite(PIN_ESC, (uint32_t)us * 16384UL / 20000UL);
}

float capDuty() {
  float vb    = constrain(vbat, 6.0f, 8.4f);
  float avail = vb - L298_DROP;
  float vm    = constrain(vmax, 0.0f, MAX_MOTOR_V);
  return constrain(vm / avail, 0.0f, 1.0f);
}

void setMotor(int en, int inA, int inB, float pct, float cap, bool invert) {
  if (pct < 2.0f) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
    ledcWrite(en, 0);
    return;
  }
  digitalWrite(inA, invert ? LOW : HIGH);
  digitalWrite(inB, invert ? HIGH : LOW);
  float d = (fminf(pct, 100.0f) / 100.0f) * cap;
  ledcWrite(en, (uint32_t)(d * 1023.0f));
}

void applyOutputs() {
  float cap = capDuty();

  float y = constrain(joyY, 0.0f, 100.0f);
  float x = constrain(joyX, -100.0f, 100.0f);
  if (y < 2.0f) x = 0;
  outL = constrain(y + x, 0.0f, 100.0f);
  outR = constrain(y - x, 0.0f, 100.0f);

  setMotor(PIN_ENB, PIN_IN3, PIN_IN4, outL, cap, LEFT_INVERT);
  setMotor(PIN_ENA, PIN_IN1, PIN_IN2, outR, cap, RIGHT_INVERT);

  int us = liftOn ? 1000 + (int)(constrain(liftPct, 0.0f, 100.0f) * 10.0f) : 1000;
  escWriteUs(us);
}

void allOff() {
  liftOn = false; liftPct = 0; joyX = 0; joyY = 0;
  applyOutputs();
}

void telemetry(int num) {
  if (num < 0) num = activeNum;
  if (num < 0 || !ws.clientIsConnected((uint8_t)num)) return;
  char b[48];
  float cap = capDuty();
  float vb  = constrain(vbat, 6.0f, 8.4f);
  snprintf(b, sizeof(b), "%d,%d,%.1f,%.1f,%d,%d",
           (int)outL, (int)outR, cap * 100.0f, cap * (vb - L298_DROP), tripped ? 1 : 0, lastTs);
  ws.sendTXT((uint8_t)num, b);
}

void onWs(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_CONNECTED) {
    for (uint8_t i = 0; i < WEBSOCKETS_SERVER_CLIENT_MAX; i++)
      if (i != num && ws.clientIsConnected(i)) ws.disconnect(i);
    activeNum = num;
    char b[40];
    snprintf(b, sizeof(b), "R:%s,%lu", resetWhy(), millis() / 1000);
    ws.sendTXT(num, b);
    return;
  }
  if (type == WStype_DISCONNECTED) {
    if ((int)num == activeNum) activeNum = -1;
    return;
  }
  if (type != WStype_TEXT) return;

  char buf[72];
  size_t n = length < sizeof(buf) - 1 ? length : sizeof(buf) - 1;
  memcpy(buf, payload, n);
  buf[n] = 0;

  int on, l, x, y, ts, ping;
  float vm, vb;
  if (sscanf(buf, "%d,%d,%d,%d,%f,%f,%d,%d", &on, &l, &x, &y, &vm, &vb, &ts, &ping) != 8) return;
  if (isnan(vm) || isnan(vb)) return;

  activeNum = num;
  lastSeen  = millis();
  lastTs    = ts;

  if (tripped) {
    bool neutral  = (x == 0 && y == 0);
    bool released = !liftTimedOut || (on == 0 && l == 0);
    if (neutral && released) {
      tripped = false;
      liftTimedOut = false;
    } else {
      telemetry(num);
      return;
    }
  }

  liftOn  = (on == 1);
  liftPct = l;
  joyX    = x;
  joyY    = y;
  vmax    = constrain(vm, 0.0f, MAX_MOTOR_V);
  vbat    = constrain(vb, 6.0f, 8.4f);
  applyOutputs();

  if (ping) telemetry(num);
}

void setup() {
  Serial.begin(115200);
  Serial.printf("Boot reason: %s\n", resetWhy());

  pinMode(PIN_IN1, OUTPUT); pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_IN3, OUTPUT); pinMode(PIN_IN4, OUTPUT);
  ledcAttach(PIN_ENA, MOT_FREQ, MOT_RES);
  ledcAttach(PIN_ENB, MOT_FREQ, MOT_RES);
  ledcAttach(PIN_ESC, ESC_FREQ, ESC_RES);

  allOff();
  delay(3000);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setHostname("hover");
  esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20);
  wifiConnect();

  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print(WiFi.status()); }
  WiFi.setTxPower(TX_POWER);
  if (LOW_LATENCY) WiFi.setSleep(false);
  Serial.printf("\nIP: %s | TX Power: %d\n", WiFi.localIP().toString().c_str(), WiFi.getTxPower());

  MDNS.begin("hover");
  MDNS.addService("ws", "tcp", 81);

  ws.begin();
  ws.onEvent(onWs);
  lastSeen = millis();
}

void loop() {
  ws.loop();

  bool active = liftOn || outL >= 2 || outR >= 2;

  if (!tripped && active && (millis() - lastSeen) > FAILSAFE_MS) {
    tripped = true;
    lostAt = millis();
    joyX = 0; joyY = 0;
    if (liftOn) liftPct = FAILSAFE_LIFT;
    applyOutputs();
    Serial.println("FAILSAFE: thrust off, lift held");
  }

  if (tripped && liftOn && LIFT_HOLD_MS && (millis() - lostAt) > LIFT_HOLD_MS) {
    allOff();
    liftTimedOut = true;
    Serial.println("FAILSAFE: lift timeout");
  }

  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiTry > 5000) {
    lastWifiTry = millis();
    WiFi.disconnect();
    wifiConnect();
  }

  if (millis() - lastTele >= 100) {
    lastTele = millis();
    telemetry(-1);
  }

  delay(1);
}
