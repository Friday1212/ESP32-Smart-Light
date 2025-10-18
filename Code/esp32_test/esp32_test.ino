#define BUTTON_PIN  27   // change this to your button's GPIO pin
#define LED_PIN     2    // onboard LED

void setup() {
  pinMode(BUTTON_PIN, INPUT); // external pull-up, so no INPUT_PULLUP here
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  int buttonState = digitalRead(BUTTON_PIN);

  if (buttonState == LOW) {  
    // Button pressed (LOW because of pull-up)
    digitalWrite(LED_PIN, HIGH);
  } else {
    // Button not pressed
    digitalWrite(LED_PIN, LOW);
  }
}
