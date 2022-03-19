#include <Arduino.h>
#include "config.h"

HardwareSerial sim(2);

int f = 0;
int s = 0;
int tRaw = 0;
float t = 0;
int danger = 0;
int pump = 0;
int gsmok = 0;
unsigned long smsT = 0;
unsigned long readT = 0;
unsigned long pumpT = 0;

void gsm(String x, int d) {
  sim.println(x);
  delay(d);
  while (sim.available()) Serial.write(sim.read());
}

void msg(String x) {
  if (gsmok == 0) return;
  sim.print("AT+CMGS=\"");
  sim.print(num);
  sim.println("\"");
  delay(900);
  sim.print(x);
  delay(100);
  sim.write(26);
  delay(2500);
  smsT = millis();
}

void pumpOn() {
  digitalWrite(relay, HIGH);
  pump = 1;
  if (pumpT == 0) pumpT = millis();
}

void pumpOff() {
  if (pump == 1 && millis() - pumpT > 15000) {
    digitalWrite(relay, LOW);
    pump = 0;
    pumpT = 0;
  }
}

void setup() {
  Serial.begin(115200);
  sim.begin(9600, SERIAL_8N1, gsmRx, gsmTx);
  pinMode(firePin, INPUT);
  pinMode(smokePin, INPUT);
  pinMode(tempPin, INPUT);
  pinMode(testPin, INPUT_PULLUP);
  pinMode(rstPin, INPUT_PULLUP);
  pinMode(relay, OUTPUT);
  pinMode(buz, OUTPUT);
  pinMode(led, OUTPUT);
  pinMode(alarmLed, OUTPUT);
  digitalWrite(relay, LOW);
  digitalWrite(buz, LOW);
  digitalWrite(alarmLed, LOW);
  delay(2000);
  gsm("AT", 1000);
  gsm("AT+CMGF=1", 1000);
  gsm("AT+CSCS=\"GSM\"", 1000);
  gsmok = 1;
  Serial.println("start");
}

void loop() {
  digitalWrite(led, millis() / 600 % 2);

  if (millis() - readT > 500) {
    readT = millis();
    f = analogRead(firePin);
    s = analogRead(smokePin);
    tRaw = analogRead(tempPin);
    t = ((float)tRaw / 4095.0) * 330.0;
    Serial.print("f=");
    Serial.print(f);
    Serial.print(" s=");
    Serial.print(s);
    Serial.print(" t=");
    Serial.println(t);
  }

  if (digitalRead(testPin) == LOW) danger = 1;
  if ((f < fireLimit && s > smokeLimit) || (f < fireLimit && t > tempLimit) || (s > smokeLimit && t > tempLimit)) danger = 1;

  if (digitalRead(rstPin) == LOW) {
    danger = 0;
    digitalWrite(buz, LOW);
    digitalWrite(alarmLed, LOW);
    pumpOff();
    delay(300);
  }

  if (danger == 1) {
    digitalWrite(buz, HIGH);
    digitalWrite(alarmLed, HIGH);
    pumpOn();
    if (millis() - smsT > 60000) {
      String m = "fire alert f:";
      m += f;
      m += " s:";
      m += s;
      m += " t:";
      m += String(t, 1);
      msg(m);
    }
  } else {
    digitalWrite(buz, LOW);
    digitalWrite(alarmLed, LOW);
    pumpOff();
  }
}
