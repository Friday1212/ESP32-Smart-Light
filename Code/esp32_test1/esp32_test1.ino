#include <WiFi.h>

const char *ssid = "Godly";
const char *password = "luckydiamond919";

WiFiServer server(80);
bool ledState = false; // Start with LED off

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);  // LED pin

  // Connect to Wi-Fi
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected.");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  Serial.println("New Client.");
  String currentLine = "";
  String request = "";

  while (client.connected()) {
    if (client.available()) {
      char c = client.read();
      request += c;
      if (c == '\n') {
        if (currentLine.length() == 0) {
          // Handle toggle request
          if (request.indexOf("GET /toggle") >= 0) {
            ledState = !ledState;
            digitalWrite(2, ledState ? HIGH : LOW);
          }

          // Send HTML with toggle switch
          client.println("HTTP/1.1 200 OK");
          client.println("Content-type:text/html");
          client.println("Connection: close");
          client.println();

          client.println("<!DOCTYPE html><html>");
          client.println("<head><meta name='viewport' content='width=device-width, initial-scale=1'>");
          client.println("<style>");
          client.println(".switch {position: relative; display: inline-block; width: 60px; height: 34px;}");
          client.println(".switch input {opacity: 0; width: 0; height: 0;}");
          client.println(".slider {position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #ccc; transition: .4s;}");
          client.println(".slider:before {position: absolute; content: ''; height: 26px; width: 26px; left: 4px; bottom: 4px; background-color: white; transition: .4s;}");
          client.println("input:checked + .slider {background-color: #2196F3;}");
          client.println("input:checked + .slider:before {transform: translateX(26px);}");
          client.println(".slider.round {border-radius: 34px;}");
          client.println(".slider.round:before {border-radius: 50%;}");
          client.println("</style></head>");

          client.println("<body style='text-align:center;'>");
          client.println("<h1>ESP32 LED Control</h1>");
          client.print("<label class='switch'>");
          client.print("<input type='checkbox' onchange=\"location.href='/toggle'\" ");
          if (ledState) client.print("checked");
          client.println(">");
          client.println("<span class='slider round'></span>");
          client.println("</label>");
          client.println("</body></html>");

          break;
        } else {
          currentLine = "";
        }
      } else if (c != '\r') {
        currentLine += c;
      }
    }
  }

  client.stop();
  Serial.println("Client Disconnected.");
}
