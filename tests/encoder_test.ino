#include <Encoder.h>

#define ENCODER_PIN_A 2
#define ENCODER_PIN_B 3

// as per encoder specs
#define PULSES_PER_REV 100
#define QUADRATURE_MULTIPLIER 4
#define COUNTS_PER_REV (PULSES_PER_REV * QUADRATURE_MULTIPLIER) // 400

Encoder myEncoder(ENCODER_PIN_A, ENCODER_PIN_B);

long oldPosition = 0;
unsigned long lastTime = millis();

void setup() {
  Serial.begin(115200);
  Serial.println("EV Encoder Diagnostic & Telemetry");
  Serial.println("Rotate shaft to begin...");
}

void loop() {
  long newPosition = myEncoder.read();
  unsigned long currentTime = millis();

  // only print as per actual state changes
  if (newPosition != oldPosition) {
    long deltaPos = newPosition - oldPosition;
    unsigned long deltaTime = currentTime - lastTime;

    // find RPM
    float rpm = 0;
    if (deltaTime > 0) {
      // (Counts / Counts per Rev) * (ms per minute / ms elapsed)
      rpm = ((float)deltaPos / COUNTS_PER_REV) * (60000.0 / deltaTime);
    }

    Serial.print("Pos: ");
    Serial.print(newPosition);
    Serial.print(" | Delta: ");
    Serial.print(deltaPos);
    Serial.print(" | RPM: ");
    Serial.println(rpm, 1);
    
    oldPosition = newPosition;
    lastTime = currentTime;
  }
}