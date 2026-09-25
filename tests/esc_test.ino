#include <Servo.h>

#define ESC_PIN 9
Servo esc;

void setup() {
  Serial.begin(115200);
  esc.attach(ESC_PIN, 1000, 2000);

  Serial.println("1500us - Neutral Startup");
  esc.writeMicroseconds(1500);
  delay(3000);

  Serial.println("1000us - Arming");
  esc.writeMicroseconds(1000);
  delay(2000);

  Serial.println("1500us - Neutral. ESC is now ARMED.");
  Serial.println("Commands: 'f' = Slow Forward, 'F' = Full Forward, 'r' = Reverse, 'n' = Neutral.");
  esc.writeMicroseconds(1500);
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    
    if (cmd == 'f') {
      Serial.println("Slow Forward (1600us)");
      esc.writeMicroseconds(1600); 
    } 
    else if (cmd == 'F') {
      Serial.println("Full Forward (2000us)");
      esc.writeMicroseconds(2000);
    } 
    else if (cmd == 'r') {
      Serial.println("Reverse (1400us)");
      esc.writeMicroseconds(1400);
    } 
    else if (cmd == 'n') {
      Serial.println("Neutral (1500us)");
      esc.writeMicroseconds(1500);
    }
  }
}