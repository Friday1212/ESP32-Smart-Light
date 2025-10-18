#include <WiFi.h>
#include <ESP32Servo.h>
#include <EEPROM.h>
#include "esp_eap_client.h"  // WPA2-Enterprise replacement

// ===== Eduroam credentials =====
#define WIFI_SSID "eduroam"
#define EAP_IDENTITY "ebrown371@gatech.edu"  // your Eduroam login
#define EAP_USERNAME "ebrown371@gatech.edu"  // usually same as identity
#define EAP_PASSWORD "T!gerwoods1021"

// ===== Servo and hardware setup =====
const int Light_On_Servo_Angle = 0;
const int Light_Off_Servo_Angle = 45;

const int Button_Pin = 27;
const int Servo_Signal_Pin = 26;
const int Led_Pin = 2;

Servo myServo;
bool Last_Button_State = HIGH;
bool Light_Switch_Mode = false;

WiFiServer server(80);

void setup() {
  Serial.begin(115200);

  // ===== Initialize hardware =====
  pinMode(Button_Pin, INPUT);
  pinMode(Led_Pin, OUTPUT);

  EEPROM.begin(512);
  Light_Switch_Mode = EEPROM.read(0);
  myServo.attach(Servo_Signal_Pin);
  myServo.write(Light_Switch_Mode ? Light_On_Servo_Angle : Light_Off_Servo_Angle);
  digitalWrite(Led_Pin, Light_Switch_Mode ? HIGH : LOW);

  // ===== Eduroam connection using esp_eap_client.h =====
  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);

  // Set up identity, username, password
  esp_eap_client_set_identity((uint8_t*)EAP_IDENTITY, strlen(EAP_IDENTITY));
  esp_eap_client_set_username((uint8_t*)EAP_USERNAME, strlen(EAP_USERNAME));
  esp_eap_client_set_password((uint8_t*)EAP_PASSWORD, strlen(EAP_PASSWORD));

  // Optional: ignore Eduroam certificate (PEAP/MSCHAPv2)
  esp_eap_client_set_ca_cert(NULL, 0);

  esp_wifi_sta_enterprise_enable();
  WiFi.begin(WIFI_SSID);

  Serial.print("Connecting to Eduroam...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  // ===== Physical button handling =====
  int Current_Button_State = digitalRead(Button_Pin);
  if (Last_Button_State == HIGH && Current_Button_State == LOW) {
    delay(50); // debounce
    if (digitalRead(Button_Pin) == LOW) toggleLight();
  }
  Last_Button_State = Current_Button_State;

  // ===== Web server handling =====
  WiFiClient client = server.available();
  if (client) {
    String request = "";
    String currentLine = "";
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        request += c;
        if (c == '\n') {
          if (currentLine.length() == 0) {
            if (request.indexOf("GET /toggle") >= 0) toggleLight();

            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();
            client.println("<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'><style>");
            client.println("body{display:flex;flex-direction:column;justify-content:center;align-items:center;height:100vh;margin:0;background-color:#ADD8E6;transition:background-color 0.5s;}");
            client.println("h1{font-size:48px;margin-bottom:50px;}");
            client.println("button{font-size:48px;padding:50px 100px;cursor:pointer;border:none;border-radius:20px;background-color:#2196F3;color:white;transition:background-color 0.3s;}");
            client.println("button:hover{background-color:#1976D2;}");
            client.println("</style></head><body>");
            client.print("<h1>");
            client.print(Light_Switch_Mode?"Light On":"Light Off");
            client.println("</h1>");
            client.println("<button onclick=\"location.href='/toggle'\">Flip Light</button>");
            client.println("</body></html>");
            break;
          } else currentLine = "";
        } else if(c != '\r') currentLine += c;
      }
    }
    client.stop();
  }
}

void toggleLight() {
  Light_Switch_Mode = !Light_Switch_Mode;
  myServo.write(Light_Switch_Mode ? Light_On_Servo_Angle : Light_Off_Servo_Angle);
  digitalWrite(Led_Pin, Light_Switch_Mode ? HIGH : LOW);
  EEPROM.write(0, Light_Switch_Mode ? 1 : 0);
  EEPROM.commit();
}
