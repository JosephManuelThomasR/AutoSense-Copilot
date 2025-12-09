#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <DHT.h>
#include <ESP32Servo.h>

/* ---------------- Pin map ---------------- */
constexpr uint8_t PIN_DHT      = 4;
constexpr uint8_t PIN_SERVO    = 18;
constexpr uint8_t PIN_BUZZER   = 19;
constexpr uint8_t PIN_RISK_LED = 23;
constexpr uint8_t PIN_STAT_LED = 25;
constexpr uint8_t PIN_BUTTON   = 2;
/* ADC channels */
constexpr uint8_t PIN_CO2      = A4;   // GPIO32
constexpr uint8_t PIN_HRV      = A5;   // GPIO33
constexpr uint8_t PIN_LUX      = A6;   // GPIO34
constexpr uint8_t PIN_NOISE    = A7;   // GPIO35


/* ---------------- Objects ---------------- */
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Adafruit_MPU6050 imu;
DHT dht(PIN_DHT, DHT22);
Servo vent;
WebServer server(80);

/* ---------------- State structs ---------------- */
struct Sensors {
  float ax, ay, az, gx, gy, gz;
  float temp, hum;
  float co2, hrv, lux, dba;
  float fidget;
  bool  button;
} s;

struct State {
  float risk   = 0.0;
  float comfort= 1.0;
  char  explanation[64] = "System booting";
  uint8_t action = 0;
} st;

/* ---------------- Helper functions ---------------- */
float mapADC(uint8_t pin, int lo, int hi) {
  return map(analogRead(pin), 0, 4095, lo, hi);
}

/* ---------------- Setup ---------------- */
void setup() {
  Serial.begin(115200);
  pinMode(PIN_RISK_LED, OUTPUT);
  pinMode(PIN_STAT_LED, OUTPUT);
  pinMode(PIN_BUTTON,   INPUT_PULLUP);
  pinMode(PIN_BUZZER,   OUTPUT);

  Wire.begin();
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.clearDisplay(); oled.setTextSize(1); oled.setTextColor(WHITE);

  dht.begin();
  imu.begin();
  imu.setAccelerometerRange(MPU6050_RANGE_4_G);
  imu.setGyroRange(MPU6050_RANGE_500_DEG);

  vent.attach(PIN_SERVO);
  vent.write(90);

  WiFi.mode(WIFI_AP);
  WiFi.softAP("Copilot-AP", "12345678");
  server.on("/api/status", []{
      StaticJsonDocument<512> doc;
      doc["risk"]     = st.risk;
      doc["comfort"]  = st.comfort;
      doc["action"]   = st.action;
      doc["explain"]  = st.explanation;
      doc["co2"]      = s.co2;
      doc["temp"]     = s.temp;
      doc["humid"]    = s.hum;
      doc["hrv"]      = s.hrv;
      doc["lux"]      = s.lux;
      doc["dba"]      = s.dba;
      String res; serializeJson(doc, res);
      server.send(200, "application/json", res);
  });
  server.begin();

  oled.println("Auto-Copilot ready");
  oled.display();
}

/* ---------------- Main loop ---------------- */
void loop() {
  server.handleClient();

  /* === Sensor sampling === */
  sensors_event_t a, g, t;
  imu.getEvent(&a, &g, &t);
  s.ax=a.acceleration.x; s.ay=a.acceleration.y; s.az=a.acceleration.z;
  s.gx=g.gyro.x;        s.gy=g.gyro.y;        s.gz=g.gyro.z;

  static float lastMag = 0;
  float mag = sqrt(s.ax*s.ax + s.ay*s.ay + s.az*s.az);
  s.fidget = fabs(mag - lastMag); lastMag = mag;

  s.temp  = dht.readTemperature(); if(isnan(s.temp))  s.temp  = 22.0;
  s.hum   = dht.readHumidity();    if(isnan(s.hum))   s.hum   = 50.0;
  s.co2   = mapADC(PIN_CO2,   400, 2000);
  s.hrv   = mapADC(PIN_HRV,    20,  100);
  s.lux   = mapADC(PIN_LUX,     0, 1000);
  s.dba   = mapADC(PIN_NOISE,  30,  100);
  s.button= !digitalRead(PIN_BUTTON);

  /* === Simple risk model (placeholder TinyML) === */
  st.risk    = 0.0;
  st.risk   += (s.co2  >1400)?0.4:0;
  st.risk   += (s.hrv  < 40)?0.2:0;
  st.risk   += (s.fidget>  2)?0.2:0;
  st.risk   = constrain(st.risk,0,1);
  st.comfort= 1.0 - fabs(22.0 - s.temp)/15.0; // crude comfort metric
  st.comfort= constrain(st.comfort,0,1);

  /* === Decide action === */
  if(st.risk>0.8){ st.action=3; strcpy(st.explanation,"Critical risk!");}
  else if(st.risk>0.6){ st.action=2; strcpy(st.explanation,"Risk rising");}
  else if(st.comfort<0.4){ st.action=1; strcpy(st.explanation,"Adjust comfort");}
  else { st.action=0; strcpy(st.explanation,"All good");}

  /* === Actuation === */
  switch(st.action){
    case 0:
      digitalWrite(PIN_RISK_LED,LOW); noTone(PIN_BUZZER); vent.write(90); break;
    case 1:
      digitalWrite(PIN_RISK_LED,LOW); noTone(PIN_BUZZER); vent.write(110); break;
    case 2:
      digitalWrite(PIN_RISK_LED,HIGH); tone(PIN_BUZZER,1000,200); vent.write(60); break;
    case 3:
      digitalWrite(PIN_RISK_LED,HIGH); tone(PIN_BUZZER,2000,500); vent.write(30); break;
  }

  /* === OLED update every second === */
  static uint32_t lastOled=0;
  if(millis()-lastOled>1000){
    oled.clearDisplay();
    oled.setCursor(0,0);
    oled.printf("Risk: %.2f\n",st.risk);
    oled.printf("Comfort: %.2f\n",st.comfort);
    oled.printf("CO2: %.0f ppm\nT: %.1fC H: %.0f%%\n",s.co2,s.temp,s.hum);
    oled.println(st.explanation);
    oled.display();
    lastOled = millis();
  }

  digitalWrite(PIN_STAT_LED, (millis()/500)%2); // heartbeat
  delay(50);
}
