#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include "LittleFS.h"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define BUZZER_PIN 25

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

WebServer server(80);
String droneHTML = "";
bool detection = false;

BLEScan* pBLEScan;
int scanTime = 5;

void buzzerAlert() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(200);
  digitalWrite(BUZZER_PIN, LOW);
}

void oledStatus(String line1, String line2) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0,0);
  display.println("DRONE SURVEILLANCE");

  display.setCursor(0,20);
  display.println(line1);

  display.setCursor(0,35);
  display.println(line2);

  display.display();
}

void handleRoot() {

  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<title>Drone Surveillance Command</title>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<style>
body {
font-family:'Courier New',monospace;
background-color:#000;
color:#0f0;
text-align:center;
padding:20px;
background-image: linear-gradient(0deg, transparent 24%, rgba(0,255,0,0.05) 25%, rgba(0,255,0,0.05) 26%, transparent 27%, transparent 74%, rgba(0,255,0,0.05) 75%, rgba(0,255,0,0.05) 76%, transparent 77%, transparent),
linear-gradient(90deg, transparent 24%, rgba(0,255,0,0.05) 25%, rgba(0,255,0,0.05) 26%, transparent 27%, transparent 74%, rgba(0,255,0,0.05) 75%, rgba(0,255,0,0.05) 76%, transparent 77%, transparent);
background-size:50px 50px;
animation:gridMove 10s linear infinite;
}

@keyframes gridMove{
0%{background-position:0 0;}
100%{background-position:50px 50px;}
}

h1{
color:#f00;
margin-bottom:20px;
text-transform:uppercase;
text-shadow:0 0 5px #f00;
}

#radar{
position:relative;
width:300px;
height:300px;
margin:0 auto 20px auto;
border-radius:50%;
border:2px solid #0f0;
background: radial-gradient(circle,#003300 0%,#000000 100%);
overflow:hidden;
box-shadow:0 0 20px #0f0;
}

#sweep{
position:absolute;
width:300px;
height:300px;
background:linear-gradient(90deg, rgba(0,255,0,0.2) 0%, rgba(0,255,0,0) 100%);
transform-origin:center;
animation:rotate 2s linear infinite;
}

@keyframes rotate{
from{transform:rotate(0deg);}
to{transform:rotate(360deg);}
}

.drone{
animation:fadeIn 1s ease-in-out;
margin:10px auto;
padding:10px;
border:1px solid #0f0;
width:90%;
background:#111;
text-align:left;
box-shadow:0 0 10px #0f0;
}

.label{
color:#f00;
font-weight:bold;
text-transform:uppercase;
text-shadow:0 0 3px #f00;
}

@keyframes fadeIn{
from{opacity:0;transform:translateY(20px);}
to{opacity:1;transform:translateY(0);}
}

</style>
</head>

<body>

<h1>Tactical Drone Surveillance Interface</h1>

<div id="radar">
<div id="sweep"></div>
</div>

<div id="list">
)rawliteral";

  html += droneHTML;

  html += R"rawliteral(
</div>

<p style="color:#888;">System refreshes every 5 seconds</p>

<script>

const detection = )rawliteral" + String(detection ? "true" : "false") + R"rawliteral(;

if(detection){
document.getElementById("radar").style.border="2px solid red";
document.getElementById("radar").style.background="radial-gradient(circle,#330000 0%,#000000 100%)";
document.getElementById("sweep").style.background="linear-gradient(90deg, rgba(255,0,0,0.2) 0%, rgba(255,0,0,0) 100%)";
}

setTimeout(()=>{location.reload();},5000);

</script>

</body>
</html>
)rawliteral";

  server.send(200,"text/html",html);
}

void setup() {

  Serial.begin(115200);
  delay(1000);

  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(21,22);

  if(!display.begin(SSD1306_SWITCHCAPVCC,0x3C)){
    Serial.println("OLED FAILED");
  }

  oledStatus("Booting System","Please wait...");

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS Mount Failed");
    return;
  }

  WiFi.softAP("DroneCommandNode","10191019");

  IPAddress IP = WiFi.softAPIP();

  Serial.println("INITIATING SURVEILLANCE PROTOCOL...");
  Serial.print("COMMAND NODE IP: ");
  Serial.println(IP);

  oledStatus("Command Node Ready",IP.toString());

  server.on("/", handleRoot);
  server.begin();

  BLEDevice::init("");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setActiveScan(true);
}

void loop() {

  droneHTML="";
  detection=false;

  oledStatus("Scanning...","WiFi + BLE");

  int n = WiFi.scanNetworks(false,true);

  for(int i=0;i<n;i++){

    String ssid = WiFi.SSID(i);
    String bssid = WiFi.BSSIDstr(i);
    int rssi = WiFi.RSSI(i);

    if(ssid.startsWith("DJI") || ssid.indexOf("drone")>=0 || ssid.indexOf("UAV")>=0 || ssid.indexOf("Autel")>=0){

      detection=true;

      buzzerAlert();
      oledStatus("DRONE DETECTED",ssid);

      String vendor="",type="",id="";
      int firstDash=ssid.indexOf('-');
      int secondDash=ssid.indexOf('-',firstDash+1);

      if(firstDash>0 && secondDash>firstDash){
        vendor=ssid.substring(0,firstDash);
        type=ssid.substring(firstDash+1,secondDash);
        id=ssid.substring(secondDash+1);
      }else{
        vendor=ssid;
      }

      droneHTML+="<div class='drone'>";
      droneHTML+="<span class='label'>TARGET ACQUIRED - WIFI</span><br>";
      droneHTML+="IDENTIFIER: "+vendor+"<br>";
      if(type!="") droneHTML+="MODEL: "+type+"<br>";
      if(id!="") droneHTML+="SERIAL: "+id+"<br>";
      droneHTML+="SIGNAL INTEL (MAC): "+bssid+"<br>";
      droneHTML+="SIGNAL STRENGTH: "+String(rssi)+" dBm";
      droneHTML+="</div>";
    }
  }

  BLEScanResults* results = pBLEScan->start(scanTime,false);

  for(int i=0;i<results->getCount();i++){

    BLEAdvertisedDevice device = results->getDevice(i);

    String name=device.getName().c_str();
    String addr=device.getAddress().toString().c_str();
    int rssi=device.getRSSI();

    if(name.indexOf("DJI")>=0 || name.indexOf("UAV")>=0 || name.indexOf("drone")>=0 || addr.startsWith("7C:DA:84")){

      detection=true;
      buzzerAlert();
      oledStatus("BLE DRONE",name);

      droneHTML+="<div class='drone'>";
      droneHTML+="<span class='label'>TARGET ACQUIRED - BLE</span><br>";
      droneHTML+="NAME: "+name+"<br>";
      droneHTML+="SIGNAL INTEL (MAC): "+addr+"<br>";
      droneHTML+="SIGNAL STRENGTH: "+String(rssi)+" dBm";
      droneHTML+="</div>";
    }
  }

  if(!detection){
    oledStatus("No Drone","Area Clear");
  }

  server.handleClient();
  delay(5000);
}