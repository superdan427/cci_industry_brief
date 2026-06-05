#include <AccelStepper.h>

AccelStepper motor1(AccelStepper::HALF4WIRE, 2,  4,  3,  5);
AccelStepper motor2(AccelStepper::HALF4WIRE, 6,  8,  7,  9);
AccelStepper motor3(AccelStepper::HALF4WIRE, 10, 12, 11, 13);

const float CO2_COEF   =  0.000435;
const float CO2_INTER  = -1.163185;
const float VOC_COEF   =  0.003247;
const float VOC_INTER  = -0.097403;
const float PM25_COEF  =  0.005549;
const float PM25_INTER = -0.049945;

float smoothCO2  = 0.5;
float smoothVOC  = 0.5;
float smoothPM25 = 0.5;

float getScore(float val, float coef, float intercept) {
  return constrain(val * coef + intercept, 0.0, 1.0);
}

void setup() {
  Serial.begin(9600);

  motor1.setMaxSpeed(1000);
  motor2.setMaxSpeed(1000);
  motor3.setMaxSpeed(1000);

  motor1.setSpeed(500);
  motor2.setSpeed(500);
  motor3.setSpeed(500);

  Serial.println("Ready.");
}

void loop() {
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
        smoothCO2  += 0.05 * (getScore(co2,  CO2_COEF,  CO2_INTER)  - smoothCO2);
        smoothVOC  += 0.08 * (getScore(voc,  VOC_COEF,  VOC_INTER)  - smoothVOC);
        smoothPM25 += 0.02 * (getScore(pm25, PM25_COEF, PM25_INTER) - smoothPM25);

        float spd1 = 50 + smoothCO2  * 600;
        float spd2 = 50 + smoothVOC  * 600;
        float spd3 = 30 + smoothPM25 * 400;

        motor1.setSpeed(spd1);
        motor2.setSpeed(spd2);
        motor3.setSpeed(spd3);

        Serial.print("CO2: ");   Serial.print(smoothCO2,  2);
        Serial.print(" VOC: ");  Serial.print(smoothVOC,  2);
        Serial.print(" PM25: "); Serial.print(smoothPM25, 2);
        Serial.print(" SPD1: "); Serial.print(spd1);
        Serial.print(" SPD2: "); Serial.print(spd2);
        Serial.print(" SPD3: "); Serial.println(spd3);
      }
    }
  }

  motor1.runSpeed();
  motor2.runSpeed();
  motor3.runSpeed();
}