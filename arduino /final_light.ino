// ─────────────────────────────────────────────────────────────
// Ambient Works — NeoPixel Light Controller
// Arduino Uno WiFi R4
// Corner rings: pins 6, 7, 8 (12px each)
// Centre rings: pin 9 (48px — 4x12 chained)
// All warm amber/gold family
// CO2   → corner pin 6 → breathing pulse
// VOC   → corner pin 7 → reactive brightness
// PM2.5 → corner pin 8 → slow warm throb
// Mean  → centre pin 9 → steady composite
// Bridge.py sends: "co2,voc,pm25\n"
// ─────────────────────────────────────────────────────────────



#include <Adafruit_NeoPixel.h>
#include <math.h>

#define PIN_CO2     6
#define PIN_VOC     7
#define PIN_PM25    8
#define PIN_CENTRE  9

#define NUM_CORNER  12
#define NUM_CENTRE  48

Adafruit_NeoPixel ringCO2   (NUM_CORNER, PIN_CO2,    NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel ringVOC   (NUM_CORNER, PIN_VOC,    NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel ringPM25  (NUM_CORNER, PIN_PM25,   NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel ringCentre(NUM_CENTRE, PIN_CENTRE, NEO_GRB + NEO_KHZ800);

// ── ML Model coefficients ────────────────────────────────────
const float CO2_COEF   =  0.000435;
const float CO2_INTER  = -1.163185;
const float VOC_COEF   =  0.003247;
const float VOC_INTER  = -0.097403;
const float PM25_COEF  =  0.005549;
const float PM25_INTER = -0.049945;

// ── Smoothed scores ──────────────────────────────────────────
float smoothCO2  = 0.5;
float smoothVOC  = 0.5;
float smoothPM25 = 0.5;

// ── Pulse phases ─────────────────────────────────────────────
float breathPhase = 0.0;
float throbPhase  = 0.0;

// ── Amber/gold colour palette ────────────────────────────────
// All rings stay in the same warm family
// R stays high, G varies with intensity, B stays near zero
void setWarm(Adafruit_NeoPixel &ring, int numPixels, float intensity) {
  intensity = constrain(intensity, 0.0, 1.0);
  uint8_t r = (uint8_t)(255 * intensity);
  uint8_t g = (uint8_t)(60  * intensity);
  uint8_t b = 0;
  for (int i = 0; i < numPixels; i++) {
    ring.setPixelColor(i, ring.Color(r, g, b));
  }
}

// ─────────────────────────────────────────────────────────────
float getScore(float val, float coef, float intercept) {
  return constrain(val * coef + intercept, 0.0, 1.0);
}

// ─────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);

  ringCO2.begin();    ringCO2.setBrightness(220);
  ringVOC.begin();    ringVOC.setBrightness(220);
  ringPM25.begin();   ringPM25.setBrightness(220);
  ringCentre.begin(); ringCentre.setBrightness(200);

  ringCO2.clear();    ringCO2.show();
  ringVOC.clear();    ringVOC.show();
  ringPM25.clear();   ringPM25.show();
  ringCentre.clear(); ringCentre.show();

  Serial.println("Light controller ready.");
}

// ─────────────────────────────────────────────────────────────
void loop() {

  // ── Read from bridge.py ────────────────────────────────────
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    int c1 = input.indexOf(',');
    int c2 = input.lastIndexOf(',');

    if (c1 > 0 && c2 > c1) {
      float co2  = input.substring(0, c1).toFloat();
      float voc  = input.substring(c1 + 1, c2).toFloat();
      float pm25 = input.substring(c2 + 1).toFloat();

      if (co2 > 0) {
        smoothCO2  += 0.10 * (getScore(co2,  CO2_COEF,  CO2_INTER)  - smoothCO2);
        smoothVOC  += 0.15 * (getScore(voc,  VOC_COEF,  VOC_INTER)  - smoothVOC);
        smoothPM25 += 0.03 * (getScore(pm25, PM25_COEF, PM25_INTER) - smoothPM25);

        Serial.print("CO2: ");   Serial.print(smoothCO2,  2);
        Serial.print(" VOC: ");  Serial.print(smoothVOC,  2);
        Serial.print(" PM25: "); Serial.println(smoothPM25, 2);
      }
    }
  }

  // ── RING CO2 — breathing pulse ────────────────────────────
  // Slow deep pulse at low CO2, faster at high CO2
  float breathSpeed = 0.012 + smoothCO2 * 0.03;
  breathPhase += breathSpeed;
  if (breathPhase > TWO_PI) breathPhase -= TWO_PI;

  float breathValue = (sin(breathPhase) + 1.0) / 2.0;
  float co2Intensity = (0.2 + smoothCO2 * 0.8) * breathValue;
  setWarm(ringCO2, NUM_CORNER, co2Intensity);
  ringCO2.show();

  // ── RING VOC — reactive brightness, no pulse ─────────────
  // Tracks VOC score directly, faster response
  // Dim baseline, brightens with VOC events
  float vocIntensity = 0.15 + smoothVOC * 0.85;
  setWarm(ringVOC, NUM_CORNER, vocIntensity);
  ringVOC.show();

  // ── RING PM2.5 — slow warm throb, lingers ────────────────
  // Very slow pulse, slow to change, residue feel
  float throbSpeed = 0.006 + smoothPM25 * 0.015;
  throbPhase += throbSpeed;
  if (throbPhase > TWO_PI) throbPhase -= TWO_PI;

  float throbValue  = (sin(throbPhase) + 1.0) / 2.0;
  float pm25Intensity = (0.2 + smoothPM25 * 0.8) * throbValue;
  setWarm(ringPM25, NUM_CORNER, pm25Intensity);
  ringPM25.show();

  // ── CENTRE RINGS — composite mean, steady ────────────────
  // No pulse — holds the room's total state
  // Minimum brightness 0.1 so never fully off
  float meanScore = (smoothCO2 + smoothVOC + smoothPM25) / 3.0;
  float centreIntensity = 0.1 + meanScore * 0.9;
  setWarm(ringCentre, NUM_CENTRE, centreIntensity);
  ringCentre.show();

  delay(16);
}