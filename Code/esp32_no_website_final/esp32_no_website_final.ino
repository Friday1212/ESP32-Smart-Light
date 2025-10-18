#include <ESP32Servo.h>

const int Light_On_Servo_Angle = 0;
const int Light_Off_Servo_Angle = 180;

const int Button_Pin = 27;         //ESP32 Input Pin from button 
const int Servo_Signal_Pin = 26;   //ESP32 Output signal Pin to Servo motor
const int Servo_Start_Angle = Light_Off_Servo_Angle;  //Start angle for Servo motor when powered on

Servo myServo;

bool Last_Button_State = HIGH; // 
bool Light_Switch_Mode = false;  //false means off, true means on

void setup() {
  // put your setup code here, to run once:
  pinMode(Button_Pin, INPUT);  //External pull-up

  myServo.attach(Servo_Signal_Pin);

  // Optional: start servo at center
  myServo.write(Servo_Start_Angle);
}

void loop() {
  // put your main code here, to run repeatedly:
  int Current_Button_State = digitalRead(Button_Pin);

  if (Last_Button_State == HIGH && Current_Button_State == LOW) {
    delay(50);  //debounce
    if (digitalRead(Button_Pin) == LOW) {
      Light_Switch_Mode = !Light_Switch_Mode;  //Toggles the value

      if (Light_Switch_Mode){
        myServo.write(Light_On_Servo_Angle);   //Turns servo Light to on angle
      } else {
        myServo.write(Light_Off_Servo_Angle);  //Turns servo Light to off angle
      }
    }
  }

  Last_Button_State = Current_Button_State;    //Updates the Last_Button_State to the Current_Button_State
}

