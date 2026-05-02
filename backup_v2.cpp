#define BLYNK_PRINT Serial

#define BLYNK_TEMPLATE_ID "TMPL6HMnilitC"
#define BLYNK_TEMPLATE_NAME "waterTank"
#define BLYNK_AUTH_TOKEN "If6M94oO0TZ0Ab5Mbm1t8fROhOFvy7cD"

#include <WiFi.h>
#include <WiFiManager.h>
#include <BlynkSimpleEsp32.h>
#include <Preferences.h>
#include <algorithm>
using std::swap;

// ================= BLYNK =================
char auth[] = BLYNK_AUTH_TOKEN;

// ================= PIN ==================
#define TRIG 5
#define ECHO 18
#define LED 2
#define TDS 33
#define Water_Flow 32

// ================= KONST ================
#define SOUND 0.034
#define MAX_D 400

#define DEF_KOSONG 400
#define DEF_PENUH 5

Preferences pref;
BlynkTimer timer;

float kosong = -1, penuh = -1, kap = 0;

// =======================================
// ============ SENSOR ====================

float readDistance()
{
  digitalWrite(TRIG, LOW);
  delayMicroseconds(5);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long d = pulseIn(ECHO, HIGH, 30000);
  if (!d)
    return -1;

  float cm = d * SOUND / 2;
  return (cm > MAX_D) ? -1 : cm;
}

float readTDS()
{
  int raw = analogRead(TDS);
  float v = raw * 3.3 / 4095;

  float ppm =
      (133.42 * v * v * v * v -
       255.86 * v * v * v +
       857.39 * v * v -
       139.91);

  return constrain(ppm, 0, 2000);
}

// =======================================
// ============ STORAGE ===================

void load()
{
  pref.begin("tank");

  kosong = pref.getFloat("k", -1);
  penuh = pref.getFloat("p", -1);
  kap = pref.getFloat("c", 0);

  pref.end();
}

void save(const char *k, float v)
{
  pref.begin("tank");
  pref.putFloat(k, v);
  pref.end();
}

// =======================================
// ============ HITUNG ====================

float persen(float now)
{
  float k = (kosong < 0) ? DEF_KOSONG : kosong;
  float p = (penuh < 0) ? DEF_PENUH : penuh;

  if (k < p)
    swap(k, p);

  return constrain(
      (k - now) / (k - p) * 100,
      0, 100);
}

// =======================================
// ============ BLYNK =====================

BLYNK_WRITE(V1)
{
  if (!param.asInt())
    return;

  float d = readDistance();
  if (d > 0)
  {
    kosong = d;
    save("k", d);
  }
}

BLYNK_WRITE(V2)
{
  if (!param.asInt())
    return;

  float d = readDistance();
  if (d > 0)
  {
    penuh = d;
    save("p", d);
  }
}

BLYNK_WRITE(V4)
{
  kap = param.asFloat();
  save("c", kap);
}

// ================= WATER FLOW =============

volatile unsigned long flowPulseCount = 0;
float flowRate = 0;
float totalLiters = 0;

void IRAM_ATTR flowISR()
{
  flowPulseCount++;
}

// =======================================
// ============ SEND ======================

void sendData()
{
  if (!Blynk.connected() || kap <= 0)
    return;

  float jarak = readDistance();
  if (jarak < 0)
    return;

  float tds = readTDS();
  float p = persen(jarak);

  float liter = p / 100 * kap;
  float m3 = liter / 1000;

  // Water flow calculation
  unsigned long pulse;
  noInterrupts();
  pulse = flowPulseCount;
  flowPulseCount = 0;
  interrupts();

  // Sensor YF-S201: 1 liter = 450 pulses (umum, cek datasheet sensor Anda)
  flowRate = (float)pulse / 450.0 * (1000.0 / 2000.0); // L/min, 2000 ms interval
  totalLiters += (float)pulse / 450.0;

  Blynk.virtualWrite(V3, p);
  Blynk.virtualWrite(V5, liter);
  Blynk.virtualWrite(V6, m3);
  Blynk.virtualWrite(V7, tds);
  Blynk.virtualWrite(V8, flowRate);    // Kirim flow rate ke V8
  Blynk.virtualWrite(V9, totalLiters); // Total volume ke V9

  digitalWrite(LED, p < 20);
}

// =======================================
// ============ WIFI + BLYNK ==============

void connectAll()
{
  WiFiManager wm;

  bool res = wm.autoConnect("WaterTank-Setup", "12345678");

  if (!res)
  {
    Serial.println("WiFi gagal");
    ESP.restart();
  }

  Serial.println("WiFi Connected");

  Blynk.config(auth);

  while (!Blynk.connected())
  {
    Blynk.connect();
    delay(500);
    Serial.print("*");
  }

  Serial.println("\nBlynk Connected");
}

// =======================================
// ============ SETUP =====================

void setup()
{
  Serial.begin(115200);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(LED, OUTPUT);
  pinMode(Water_Flow, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(Water_Flow), flowISR, RISING);

  load();

  connectAll();

  timer.setInterval(2000, sendData);
}

// =======================================
// ============ LOOP ======================

void loop()
{
  if (!Blynk.connected())
  {
    Blynk.connect();
  }

  Blynk.run();
  timer.run();
}