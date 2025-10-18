#include <ESP32Servo.h>

#define BUTTON_PIN  27   // Change to your button pin
#define SERVO_PIN   26   // MG996R signal pin
int START_ANGLE = 90     // Start Angle when ESP32S powers on

Servo myServo;

bool lastButtonState = HIGH;  // External pull-up: HIGH when unpressed
bool servoDirection = false;  // false = one way, true = other way

void setup() {
  pinMode(BUTTON_PIN, INPUT); // External pull-up
  pinMode(LED_PIN, OUTPUT);

  myServo.attach(SERVO_PIN);

  // Optional: start servo at center
  myServo.write(START_ANGLE);
}

void loop() {
  int buttonState = digitalRead(BUTTON_PIN);

  // LED logic: ON when button pressed
  digitalWrite(LED_PIN, (buttonState == LOW) ? HIGH : LOW);

  // Button press detection (toggle on press)
  if (buttonState == LOW && lastButtonState == HIGH) {
    delay(50); // debounce
    if (digitalRead(BUTTON_PIN) == LOW) {
      servoDirection = !servoDirection; // Toggle direction

      if (servoDirection) {
        myServo.write(0);   // One direction
      } else {
        myServo.write(180); // Opposite direction
      }
    }
  }

  lastButtonState = buttonState;
}
