#include <WiFi.h>
#include <SPIFFS.h>
#include <time.h>

const char* ssid = "Godly";
const char* password = "luckydiamond919";

WiFiServer server(80);
#define LED_PIN 2
bool ledState = false;

#define MAX_EVENTS 20
unsigned long lastToggleMillis = 0;

struct ScheduledEvent {
  int hour;
  int minute;
  bool isPM;
  int dayOfWeek; // 0 = Sunday
  bool recurring;
  bool actionOn; // true = ON, false = OFF
  bool active;   // is this slot used
};

ScheduledEvent events[MAX_EVENTS];
const char* EVENTS_FILE = "/events.json";

// ---------------- Helper Functions ----------------
void loadEvents() {
  if (!SPIFFS.begin(true)) { Serial.println("SPIFFS Mount Failed"); return; }
  if (!SPIFFS.exists(EVENTS_FILE)) return;

  File file = SPIFFS.open(EVENTS_FILE, "r");
  if (!file) return;
  String json = file.readString();
  file.close();

  int idx = 0;
  int start = 0;
  while (idx < MAX_EVENTS && start < json.length()) {
    int objStart = json.indexOf("{", start);
    if (objStart == -1) break;
    int objEnd = json.indexOf("}", objStart);
    if (objEnd == -1) break;

    String obj = json.substring(objStart + 1, objEnd);
    ScheduledEvent e = {};
    e.active = true;

    int hIndex = obj.indexOf("h:");
    int mIndex = obj.indexOf("m:");
    int pmIndex = obj.indexOf("pm:");
    int dowIndex = obj.indexOf("dow:");
    int rIndex = obj.indexOf("r:");
    int aIndex = obj.indexOf("a:");

    e.hour = obj.substring(hIndex + 2, obj.indexOf(",", hIndex)).toInt();
    e.minute = obj.substring(mIndex + 2, obj.indexOf(",", mIndex)).toInt();
    e.isPM = obj.substring(pmIndex + 3, obj.indexOf(",", pmIndex)) == "1";
    e.dayOfWeek = obj.substring(dowIndex + 4, obj.indexOf(",", dowIndex)).toInt();
    e.recurring = obj.substring(rIndex + 2, obj.indexOf(",", rIndex)) == "1";
    e.actionOn = obj.substring(aIndex + 2) == "1";

    events[idx++] = e;
    start = objEnd + 1;
  }
}

void saveEvents() {
  File file = SPIFFS.open(EVENTS_FILE, "w");
  if (!file) return;

  file.print("[");
  bool first = true;
  for (int i = 0; i < MAX_EVENTS; i++) {
    if (!events[i].active) continue;
    if (!first) file.print(",");
    file.print("{");
    file.print("h:" + String(events[i].hour) + ",");
    file.print("m:" + String(events[i].minute) + ",");
    file.print("pm:" + String(events[i].isPM ? 1 : 0) + ",");
    file.print("dow:" + String(events[i].dayOfWeek) + ",");
    file.print("r:" + String(events[i].recurring ? 1 : 0) + ",");
    file.print("a:" + String(events[i].actionOn ? 1 : 0));
    file.print("}");
    first = false;
  }
  file.print("]");
  file.close();
}

int hour24(int hour, bool isPM) {
  if (isPM && hour < 12) return hour + 12;
  if (!isPM && hour == 12) return 0;
  return hour;
}

void checkScheduledEvents(struct tm* timeinfo) {
  int wday = timeinfo->tm_wday;
  int hour = timeinfo->tm_hour;
  int minute = timeinfo->tm_min;

  for (int i = 0; i < MAX_EVENTS; i++) {
    if (!events[i].active) continue;
    int evHour = hour24(events[i].hour, events[i].isPM);
    int evMin = events[i].minute;

    if (evHour == hour && evMin == minute) {
      if (events[i].recurring && events[i].dayOfWeek == wday) {
        ledState = events[i].actionOn;
        digitalWrite(LED_PIN, ledState ? HIGH : LOW);
      } else if (!events[i].recurring && events[i].dayOfWeek == wday) {
        ledState = events[i].actionOn;
        digitalWrite(LED_PIN, ledState ? HIGH : LOW);
        events[i].active = false;
        saveEvents();
      }
    }
  }
}

// ---------------- Web Page Helpers ----------------
String page1HTML() {
  String html = "<!DOCTYPE html><html>";
  html += "<head><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<title>ESP32 Light System</title>";
  html += "<style>";

  html += "body { font-family: 'Arial', sans-serif; text-align: center; ";
  html += "transition: background 0.6s, color 0.6s; "; // transition fixed
  html += "background: " + String(ledState ? "#f7f1e3" : "#2c3e50") + "; ";
  html += "color: " + String(ledState ? "#000000" : "#eaeaea") + "; margin:0; height:100vh; }";

  html += ".title { position:absolute; top:25%; left:50%; transform:translate(-50%, -50%); font-size:3em; line-height:1.2em; }";

  html += ".switch { position:absolute; top:50%; left:50%; transform:translate(-50%, -50%) scale(1.0); width:150px; height:75px; }";
  html += ".switch input { opacity:0; width:0; height:0; }";
  html += ".slider { position:absolute; cursor:pointer; top:0; left:0; right:0; bottom:0; ";
  html += "background:#ccc; border-radius:60px; display:flex; align-items:center; justify-content:space-between; padding:0 10px; font-weight:bold; color:white; transition:0.2s; }";
  html += ".slider .on { color:#2ecc71; }";
  html += ".slider .off { color:#7f8c8d; }";
  html += ".slider:before { content:''; position:absolute; height:65px; width:65px; left:5px; bottom:5px; background:white; border-radius:50%; transition:0.2s; }";
  html += "input:checked + .slider:before { transform: translateX(70px); }";
  html += "input:checked + .slider { background:#a3d2ca; }";

  html += "#scheduleBtn { position:absolute; top:75%; left:50%; transform:translate(-50%, -50%); font-size:2em; padding:20px 50px; background:#4caf50; color:white; border:none; border-radius:15px; cursor:pointer; transition:0.2s; }";
  html += "#scheduleBtn:hover { background:#45a049; }";

  html += "</style></head><body>";

  html += "<div class='title'><div>ESP32</div><div>Light System</div></div>";

  html += "<label class='switch'>";
  html += "<input type='checkbox' id='toggleSwitch' onchange='toggleLight()' " + String(ledState?"checked":"") + ">";
  html += "<span class='slider'><span class='on'>ON</span><span class='off'>OFF</span></span>";
  html += "</label>";

  html += "<button id='scheduleBtn' onclick=\"location.href='/schedule'\">Schedule</button>";

  html += "<script>";
  html += "let lastToggle = 0;";
  html += "function toggleLight(){";
  html += "let now = Date.now();";
  html += "if(now - lastToggle < 3000) return;";
  html += "lastToggle = now;";
  html += "document.getElementById('toggleSwitch').disabled = true;";
  html += "fetch('/toggle').then(()=>{document.getElementById('toggleSwitch').disabled=false;});";
  html += "}";

  html += "setInterval(async ()=>{";
  html += "const res = await fetch('/ledstate');";
  html += "const state = await res.text();";
  html += "let ledOn = state=='1';";
  html += "document.body.style.background = ledOn?'#f7f1e3':'#2c3e50';";
  html += "document.body.style.color = ledOn?'#000':'#eaeaea';";
  html += "},500);";

  html += "</script>";
  html += "</body></html>";
  return html;
}

// ---------------- Schedule Page ----------------
String page2HTML(struct tm* timeinfo) {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<title>Scheduled Events</title>";
  html += "<style>";
  html += "body{font-family:Arial,sans-serif;text-align:center;margin:0;padding:0;background:#7f8c8d;color:#eaeaea;transition:0.3s;}";
  html += "h1{margin-top:20px;font-size:2em;color:#fff;}";
  html += ".card{background:#95a5a6;padding:20px;margin:20px auto;width:90%;border-radius:15px;box-shadow:0 0 10px rgba(0,0,0,0.3);}";
  html += "select,input[type=submit]{padding:10px;margin:5px;font-size:1em;border-radius:8px;border:none;}";
  html += "table{margin:auto;margin-top:20px;border-collapse:collapse;width:90%;}";
  html += "th,td{padding:10px;border:1px solid #555;}";
  html += "button,a{padding:10px 20px;margin:5px;text-decoration:none;border-radius:10px;background:#4caf50;color:white;cursor:pointer;}";
  html += "button:hover,a:hover{background:#45a049;}";
  html += "</style></head><body>";

  html += "<h1>Scheduled Events</h1>";

  int curHour = timeinfo->tm_hour % 12;
  if (curHour == 0) curHour = 12;
  bool curPM = timeinfo->tm_hour >= 12;
  int curMin = timeinfo->tm_min;
  int curDow = timeinfo->tm_wday;

  html += "<div class='card'><form action='/add' method='GET'>";
  html += "Hour: <select name='hour'>";
  for(int h=1; h<=12; h++){
    html += String("<option value='") + String(h) + "'";
    if(h==curHour) html += " selected";
    html += ">" + String(h) + "</option>";
  }
  html += "</select> ";
  html += "Minute: <select name='minute'>";
  for(int m=0; m<60; m++){
    html += String("<option value='") + String(m) + "'";
    if(m==curMin) html += " selected";
    html += ">" + String(m) + "</option>";
  }
  html += "</select> ";
  html += "AM/PM: <select name='ampm'>";
  html += String("<option value='0'") + (!curPM?" selected":"") + ">AM</option>";
  html += String("<option value='1'") + (curPM?" selected":"") + ">PM</option>";
  html += "</select> ";
  html += "Day: <select name='dow'>";
  const char* days[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
  for(int d=0; d<7; d++){
    html += String("<option value='") + String(d) + "'";
    if(d==curDow) html += " selected";
    html += ">" + String(days[d]) + "</option>";
  }
  html += "</select> ";
  html += "Recurring: <input type='checkbox' name='recurring'> ";
  html += "Action: <select name='action'><option value='1'>On</option><option value='0'>Off</option></select> ";
  html += "<input type='submit' value='Add'>";
  html += "</form></div>";

  html += "<table><tr><th>Time</th><th>Day</th><th>Recurring</th><th>Action</th><th>Delete</th></tr>";
  for(int i=0;i<MAX_EVENTS;i++){
    if(!events[i].active) continue;
    html += "<tr>";
    html += "<td>" + String(events[i].hour) + ":" + String(events[i].minute) + " " + (events[i].isPM?"PM":"AM") + "</td>";
    html += "<td>" + String(days[events[i].dayOfWeek]) + "</td>";
    html += "<td>" + String(events[i].recurring?"Yes":"No") + "</td>";
    html += "<td>" + String(events[i].actionOn?"On":"Off") + "</td>";
    html += "<td><a href='/delete?idx=" + String(i) + "' onclick=\"return confirm('Are you sure?');\">Delete</a></td>";
    html += "</tr>";
  }
  html += "</table>";
  html += "<br><button onclick=\"location.href='/'\">Back</button>";
  html += "</body></html>";
  return html;
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, ledState ? HIGH : LOW);

  if(!SPIFFS.begin(true)){ Serial.println("SPIFFS failed"); }
  loadEvents();

  WiFi.begin(ssid,password);
  Serial.print("Connecting to WiFi");
  while(WiFi.status()!=WL_CONNECTED){ delay(500); Serial.print("."); }
  Serial.println("\nWiFi connected: "+WiFi.localIP().toString());

  configTime(0,0,"pool.ntp.org","time.nist.gov");
  setenv("TZ","CST6CDT",1);
  tzset();

  server.begin();
}

// ---------------- Loop ----------------
void loop() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){ return; }
  checkScheduledEvents(&timeinfo);

  WiFiClient client = server.available();
  if(!client) return;

  String req = "";
  String currentLine = "";
  while(client.connected()){
    if(client.available()){
      char c = client.read();
      req += c;
      if(c=='\n'){
        if(currentLine.length()==0){
          if(req.indexOf("GET /toggle")>=0){
            unsigned long now = millis();
            if(now - lastToggleMillis >= 3000){
              ledState = !ledState;
              digitalWrite(LED_PIN, ledState?HIGH:LOW);
              lastToggleMillis = now;
            }
          }

          if(req.indexOf("GET /ledstate")>=0){
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/plain");
            client.println("Connection: close");
            client.println();
            client.print(ledState? "1":"0");
            break;
          }

          if(req.indexOf("GET /add")>=0){
            int h = req.substring(req.indexOf("hour=")+5, req.indexOf("&", req.indexOf("hour="))).toInt();
            int m = req.substring(req.indexOf("minute=")+7, req.indexOf("&", req.indexOf("minute="))).toInt();
            bool pm = req.substring(req.indexOf("ampm=")+5, req.indexOf("&", req.indexOf("ampm="))).toInt()==1;
            int dow = req.substring(req.indexOf("dow=")+4, req.indexOf("&", req.indexOf("dow="))).toInt();
            bool rec = req.indexOf("recurring=on")>=0;
            bool action = req.substring(req.indexOf("action=")+7, req.indexOf(" ", req.indexOf("action=")+7)).toInt()==1;
            for(int i=0;i<MAX_EVENTS;i++){
              if(!events[i].active){
                events[i] = {h,m,pm,dow,rec,action,true};
                saveEvents();
                break;
              }
            }
          }

          if(req.indexOf("GET /delete")>=0){
            int idx = req.substring(req.indexOf("idx=")+4).toInt();
            if(idx>=0 && idx<MAX_EVENTS){
              events[idx].active=false;
              saveEvents();
            }
          }

          client.println("HTTP/1.1 200 OK");
          client.println("Content-type:text/html");
          client.println("Connection: close");
          client.println();
          if(req.indexOf("/schedule")>=0 || req.indexOf("/add")>=0 || req.indexOf("/delete")>=0){
            client.println(page2HTML(&timeinfo));
          } else {
            client.println(page1HTML());
          }

          break;
        } else { currentLine=""; }
      } else if(c!='\r'){ currentLine+=c; }
    }
  }
  client.stop();
}
