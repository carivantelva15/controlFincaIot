#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <DHT.h>

// ======================================================
// 🔧 CONFIGURACIÓN MQTT
// ======================================================
const char* mqtt_server = "8669a236a2234c44aacf31ace0907abd.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_user = "control-fincaIot";
const char* mqtt_pass = "Pasocananeo15*";

const char* DEVICE_ID = "0648";

// ======================================================
// 📡 OBJETOS
// ======================================================
WiFiClientSecure espClient;
PubSubClient client(espClient);
WiFiManager wm;

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -18000);

// ======================================================
// 🌡 SENSOR
// ======================================================
#define DHTPIN D7
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ======================================================
// 🔌 PINES RELÉS (EVITAR D3/D4)
// ======================================================
#define R1 D1
#define R2 D2
#define R3 D5
#define R4 D6

#define LED_STATUS D0
#define LED_SOS D8

// ======================================================
// 🧠 ESTADOS
// ======================================================
bool r1=false, r2=false, r3=false, r4=false;

// último estado publicado (evita spam MQTT)
bool lastR1=false, lastR2=false, lastR3=false, lastR4=false;

// timers
unsigned long t2=0, t3=0, t4=0;
unsigned long lastSensor=0;
unsigned long lastReconnect=0;

// control manual rele1
bool manualR1=false;
unsigned long tManualR1=0;

// ======================================================
// ⚙️ APLICAR RELÉS (LÓGICA INVERSA)
// ======================================================
void applyRelays() {
  digitalWrite(R1, r1 ? LOW : HIGH);
  digitalWrite(R2, r2 ? LOW : HIGH);
  digitalWrite(R3, r3 ? LOW : HIGH);
  digitalWrite(R4, r4 ? LOW : HIGH);
}

// ======================================================
// 📤 PUBLICAR SOLO SI CAMBIA (ANTI LOOP)
// ======================================================
void publishState() {

  if (r1 != lastR1) {
    client.publish("finca/0648/estado/rele1", r1 ? "ON":"OFF", true);
    lastR1 = r1;
  }

  if (r2 != lastR2) {
    client.publish("finca/0648/estado/rele2", r2 ? "ON":"OFF", true);
    lastR2 = r2;
  }

  if (r3 != lastR3) {
    client.publish("finca/0648/estado/rele3", r3 ? "ON":"OFF", true);
    lastR3 = r3;
  }

  if (r4 != lastR4) {
    client.publish("finca/0648/estado/rele4", r4 ? "ON":"OFF", true);
    lastR4 = r4;
  }
}

// ======================================================
// 📥 CALLBACK MQTT (SOLO COMANDOS)
// ======================================================
void callback(char* topic, byte* payload, unsigned int length) {

  String t = String(topic);

  // 🚫 ignorar estados (CRÍTICO)
  if (t.indexOf("/estado/") != -1) return;

  String msg;
  for (unsigned int i=0;i<length;i++) msg += (char)payload[i];
  msg.trim();

  Serial.println("CMD: " + t + " -> " + msg);

  digitalWrite(LED_STATUS, HIGH);

  // ================= COMANDOS =================

  if (t == "finca/0648/cmd/rele1") {
    r1 = (msg == "ON");
    manualR1 = true;
    tManualR1 = millis();
  }

  if (t == "finca/0648/cmd/rele2" && msg=="ON") {
    r2 = true;
    t2 = millis();
  }

  if (t == "finca/0648/cmd/rele3" && msg=="ON") {
    r3 = true;
    t3 = millis();
  }

  if (t == "finca/0648/cmd/rele4" && msg=="ON") {
    r4 = true;
    t4 = millis();
  }

  if (t == "finca/0648/cmd/sos") {
    digitalWrite(LED_SOS, HIGH);
    client.publish("finca/0648/log", "SOS ACTIVADO");
  }

  applyRelays();
  publishState();

  digitalWrite(LED_STATUS, LOW);
}

// ======================================================
// 🔄 RECONEXIÓN MQTT
// ======================================================
void reconnect() {

  if (!client.connected() && millis()-lastReconnect>5000) {

    lastReconnect = millis();

    Serial.println("Conectando MQTT...");

    if (client.connect("FINCA_ESP", mqtt_user, mqtt_pass)) {

      Serial.println("MQTT OK");

      // 🔥 SOLO COMANDOS
      client.subscribe("finca/0648/cmd/#");

      publishState();

    } else {
      Serial.println("MQTT FAIL");
    }
  }
}

// ======================================================
// ⚙️ SETUP
// ======================================================
void setup() {

  Serial.begin(115200);
  Serial.println("\n=== FINCA IOT PRO FIX ===");

  pinMode(R1, OUTPUT);
  pinMode(R2, OUTPUT);
  pinMode(R3, OUTPUT);
  pinMode(R4, OUTPUT);

  pinMode(LED_STATUS, OUTPUT);
  pinMode(LED_SOS, OUTPUT);

  // 🔒 estado seguro inicial
  digitalWrite(R1, HIGH);
  digitalWrite(R2, HIGH);
  digitalWrite(R3, HIGH);
  digitalWrite(R4, HIGH);

  delay(2000);

  // WiFi
  wm.autoConnect("FINCA_SETUP");

  // MQTT seguro TLS
  espClient.setInsecure();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  // NTP
  timeClient.begin();

  // sensor
  dht.begin();
}

// ======================================================
// 🔁 LOOP
// ======================================================
void loop() {

  // WiFi watchdog
  if (WiFi.status() != WL_CONNECTED) {
    wm.autoConnect("FINCA_SETUP");
  }

  reconnect();
  client.loop();

  // tiempo
  timeClient.update();
  int h = timeClient.getHours();
  int m = timeClient.getMinutes();

  // ================= RELE 1 AUTOMÁTICO =================
  bool autoR1 = (h > 18 || (h==18 && m>=30) || h < 5);

  // respeta manual 1 hora
  if (manualR1 && millis()-tManualR1 < 3600000) {
    // mantiene manual
  } else {
    manualR1 = false;
    r1 = autoR1;
  }

  // ================= TEMPORIZADORES =================
  if (r2 && millis()-t2 > 1200000) r2 = false;
  if (r3 && millis()-t3 > 20000)   r3 = false;
  if (r4 && millis()-t4 > 300000)  r4 = false;

  applyRelays();

  // ================= SENSOR =================
  if (millis()-lastSensor > 10000) {

    float temp = dht.readTemperature();
    float hum  = dht.readHumidity();

    if (!isnan(temp)) {
      client.publish("finca/0648/temperatura", String(temp).c_str());
      Serial.println("Temp: " + String(temp));
    }

    if (!isnan(hum)) {
      client.publish("finca/0648/humedad", String(hum).c_str());
      Serial.println("Hum: " + String(hum));
    }

    publishState();

    lastSensor = millis();
  }

  yield();
}