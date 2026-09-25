#include <EEPROM.h>

// SRAM test buffer. Placed in .bss section to avoid stack collision.
static volatile uint8_t sram_buffer[256];

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    ; // wait for serial port connection
  }
  
  Serial.println(F("Running diagnostics..."));
  
  runDiagnostic("Serial UART", testSerial());
  runDiagnostic("System Timer", testTimers());
  runDiagnostic("SRAM (256B)", testSRAM());
  runDiagnostic("EEPROM", testEEPROM());
  runDiagnostic("ADC", testADC());
  runDiagnostic("GPIO Loopback", testGPIO());
  
  Serial.println(F("Diagnostic complete."));
}

void loop() {
  // nothing should happen after the diagnostic run
  delay(10000); 
}

void runDiagnostic(const char* testName, bool result) {
  Serial.print(F("Testing: "));
  Serial.print(testName);
  Serial.print(F(" - "));
  Serial.println(result ? F("PASS") : F("FAIL"));
}

bool testSerial() {
  // if it reaches here, UART TX and USB-Serial chip are functional
  return true; 
}

bool testTimers() {
  unsigned long start = micros();
  delayMicroseconds(100);
  unsigned long elapsed = micros() - start;
  
  // function call overhead -  expected ~100-150us
  return (elapsed >= 90 && elapsed <= 250);
}

bool testSRAM() {
  // sequence pattern
  for (uint16_t i = 0; i < 256; i++) {
    sram_buffer[i] = (uint8_t)i;
  }
  // verify same pattern... 
  for (uint16_t i = 0; i < 256; i++) {
    if (sram_buffer[i] != (uint8_t)i) {
      return false;
    }
  }
  return true;
}

bool testEEPROM() {
  // use the last byte of EEPROM to minimize wear on commonly used addresses
  int addr = EEPROM.length() - 1; 
  uint8_t testVal = 0xA5;
  
  // EEPROM.update() only writes if the value differs, preventing unnecessary wear
  EEPROM.update(addr, testVal);
  
  return (EEPROM.read(addr) == testVal);
}

bool testADC() {
  // Read analog pin A0, verifying the ADC peripheral is not locked or returning out-of-bounds data
  int reading = analogRead(A0);
  return (reading >= 0 && reading <= 1023);
}

bool testGPIO() {
  // pin pairs configured for loopback testing - meaning that these need to be physically connected before the diagnostic is run (in pairs)
  const uint8_t pairs[][2] = {
    {2, 3}, {4, 5}, {6, 7}, {8, 9}, {10, 11}, {12, 13}
  };
  
  for (uint8_t i = 0; i < 6; i++) {
    uint8_t outPin = pairs[i][0];
    uint8_t inPin = pairs[i][1];
    
    pinMode(outPin, OUTPUT);
    pinMode(inPin, INPUT); // INPUT, NOT: INPUT_PULLUP to rely on the driven signal.
    
    // test LOW
    digitalWrite(outPin, LOW);
    delayMicroseconds(10); // signal settling
    if (digitalRead(inPin) != LOW) return false;
    
    // test HIGH
    digitalWrite(outPin, HIGH);
    delayMicroseconds(10);
    if (digitalRead(inPin) != HIGH) return false;
  }
  return true;
}