#include <WiFi.h>
#include <esp_wifi.h>
#include <BLEDevice.h>
#include <BLEAdvertising.h>

BLEAdvertising *advertising;

struct DroneProfile{
  const char* vendor;
  const char* model;
  uint8_t oui[3];
};

DroneProfile drones[5]={
  {"DJI","Mavic3",{0x60,0x60,0x1F}},
  {"DJI","Mini3",{0x34,0xD2,0x62}},
  {"Autel","EVO2",{0x48,0x1D,0x70}},
  {"UAV","Recon",{0x7C,0xDA,0x84}},
  {"DJI","Phantom4",{0x90,0x03,0xB7}}
};

int profileIndex=0;

String ssid;
String bleName;
uint8_t macAddr[6];

unsigned long lastSwitch=0;
unsigned long lastMove=0;

wifi_power_t flightPath[]={
WIFI_POWER_8_5dBm,
WIFI_POWER_11dBm,
WIFI_POWER_13dBm,
WIFI_POWER_15dBm,
WIFI_POWER_17dBm,
WIFI_POWER_19_5dBm,
WIFI_POWER_17dBm,
WIFI_POWER_15dBm,
WIFI_POWER_11dBm
};

int pathIndex=0;

String randomSerial(){
  return String(random(1000,9999));
}

void randomMAC(uint8_t oui[3]){
  macAddr[0]=oui[0];
  macAddr[1]=oui[1];
  macAddr[2]=oui[2];
  macAddr[3]=random(0,255);
  macAddr[4]=random(0,255);
  macAddr[5]=random(0,255);
}

void startDrone(){

  DroneProfile d=drones[profileIndex];

  String serial=randomSerial();

  ssid=String(d.vendor)+"-"+String(d.model)+"-"+serial;
  bleName=String(d.vendor)+"_drone_"+serial;

  randomMAC(d.oui);

  WiFi.softAPdisconnect(true);

  esp_wifi_set_mac(WIFI_IF_AP,macAddr);

  WiFi.softAP(ssid.c_str(),"12345678");

  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  wifi_config_t conf;
  esp_wifi_get_config(WIFI_IF_AP,&conf);
  conf.ap.beacon_interval=102;
  esp_wifi_set_config(WIFI_IF_AP,&conf);

  BLEDevice::deinit(true);
  BLEDevice::init(bleName.c_str());

  advertising=BLEDevice::getAdvertising();

  BLEAdvertisementData adv;
  adv.setName(bleName.c_str());

  advertising->setAdvertisementData(adv);
  advertising->start();

  Serial.println("===== DRONE SIM =====");
  Serial.println(ssid);
  Serial.println(bleName);
  Serial.printf("%02X:%02X:%02X:%02X:%02X:%02X\n",
  macAddr[0],macAddr[1],macAddr[2],
  macAddr[3],macAddr[4],macAddr[5]);

  pathIndex=0;
}

void simulateFlight(){

  WiFi.setTxPower(flightPath[pathIndex]);

  pathIndex++;

  if(pathIndex>=sizeof(flightPath)/sizeof(flightPath[0]))
  pathIndex=0;
}

void setup(){

  Serial.begin(115200);

  randomSeed(esp_random());

  WiFi.mode(WIFI_AP);

  startDrone();
}

void loop(){

  if(millis()-lastMove>3000){
    simulateFlight();
    lastMove=millis();
  }

  if(millis()-lastSwitch>30000){

    profileIndex++;

    if(profileIndex>=5)
    profileIndex=0;

    startDrone();

    lastSwitch=millis();
  }

  delay(50);
}