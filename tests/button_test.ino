const uint8_t BUTTON_PIN = 7;
int lastButtonState = HIGH; // using internal pull-up, so HIGH means not pressed

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {
  int currentButtonState = digitalRead(BUTTON_PIN);

  // Detect state change
  if (currentButtonState != lastButtonState) {
    if (currentButtonState == LOW) {
      // pressed
    } else {
      // released
    }
    
    // Minimal debounce delay to filter mechanical switch bounce
    delay(50); 
  }
  
  lastButtonState = currentButtonState;
}