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

NTPClient timeClient(
  ntpUDP,
  "pool.ntp.org",
  -18000
);

// ======================================================
// 🌡 SENSOR DHT22
// ======================================================
#define DHTPIN D7
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// ======================================================
// 🔌 PINES RELÉS
// ======================================================
#define R1 D1
#define R2 D2
#define R3 D5
#define R4 D6

// ======================================================
// 💡 LEDS
// ======================================================
#define LED_STATUS D0
#define LED_SOS D8

// ======================================================
// 🧠 ESTADOS RELÉS
// ======================================================
bool r1 = false;
bool r2 = false;
bool r3 = false;
bool r4 = false;

// ======================================================
// 🧠 ÚLTIMO ESTADO PUBLICADO
// EVITA SPAM MQTT
// ======================================================
bool lastR1 = false;
bool lastR2 = false;
bool lastR3 = false;
bool lastR4 = false;

// ======================================================
// ⏱ TEMPORIZADORES
// ======================================================
unsigned long t2 = 0;
unsigned long t3 = 0;
unsigned long t4 = 0;

// ======================================================
// 🕒 CONTROL MANUAL RELE1
// ======================================================
bool manualR1 = false;

unsigned long tManualR1 = 0;

// ======================================================
// ⏱ SISTEMA
// ======================================================
unsigned long lastSensor = 0;
unsigned long lastReconnect = 0;

// ======================================================
// ⚙️ APLICAR ESTADO A RELÉS
// LÓGICA INVERSA:
// LOW = ON
// HIGH = OFF
// ======================================================
void applyRelays() {

  digitalWrite(R1, r1 ? LOW : HIGH);
  digitalWrite(R2, r2 ? LOW : HIGH);
  digitalWrite(R3, r3 ? LOW : HIGH);
  digitalWrite(R4, r4 ? LOW : HIGH);
}

// ======================================================
// 📤 PUBLICAR ESTADOS SOLO SI CAMBIAN
// ======================================================
void publishState() {

  // ==================================================
  // RELE 1
  // ==================================================
  if (r1 != lastR1) {

    client.publish(
      "finca/0648/estado/rele1",
      r1 ? "ON":"OFF",
      true
    );

    lastR1 = r1;

    Serial.println(
      "R1 -> " +
      String(r1 ? "ON":"OFF")
    );
  }

  // ==================================================
  // RELE 2
  // ==================================================
  if (r2 != lastR2) {

    client.publish(
      "finca/0648/estado/rele2",
      r2 ? "ON":"OFF",
      true
    );

    lastR2 = r2;

    Serial.println(
      "R2 -> " +
      String(r2 ? "ON":"OFF")
    );
  }

  // ==================================================
  // RELE 3
  // ==================================================
  if (r3 != lastR3) {

    client.publish(
      "finca/0648/estado/rele3",
      r3 ? "ON":"OFF",
      true
    );

    lastR3 = r3;

    Serial.println(
      "R3 -> " +
      String(r3 ? "ON":"OFF")
    );
  }

  // ==================================================
  // RELE 4
  // ==================================================
  if (r4 != lastR4) {

    client.publish(
      "finca/0648/estado/rele4",
      r4 ? "ON":"OFF",
      true
    );

    lastR4 = r4;

    Serial.println(
      "R4 -> " +
      String(r4 ? "ON":"OFF")
    );
  }
}

// ======================================================
// 📥 CALLBACK MQTT
// ======================================================
void callback(
  char* topic,
  byte* payload,
  unsigned int length
) {

  String t = String(topic);

  // ==================================================
  // IGNORAR TOPICS ESTADO
  // ==================================================
  if (t.indexOf("/estado/") != -1) return;

  // ==================================================
  // PAYLOAD A STRING
  // ==================================================
  String msg;

  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  msg.trim();

  Serial.println(
    "CMD -> " + t + " : " + msg
  );

  digitalWrite(LED_STATUS, HIGH);

  // ==================================================
  // RELE 1
  // ==================================================
  if (t == "finca/0648/cmd/rele1") {

    r1 = (msg == "ON");

    manualR1 = true;

    tManualR1 = millis();

    publishState();
  }

  // ==================================================
  // RELE 2
  // ON = inicia temporizador
  // OFF = apaga inmediato
  // ==================================================
  if (t == "finca/0648/cmd/rele2") {

    if (msg == "ON") {

      r2 = true;

      t2 = millis();
    }

    if (msg == "OFF") {

      r2 = false;
    }

    publishState();
  }

  // ==================================================
  // RELE 3
  // ==================================================
  if (t == "finca/0648/cmd/rele3") {

    if (msg == "ON") {

      r3 = true;

      t3 = millis();
    }

    if (msg == "OFF") {

      r3 = false;
    }

    publishState();
  }

  // ==================================================
  // RELE 4
  // ==================================================
  if (t == "finca/0648/cmd/rele4") {

    if (msg == "ON") {

      r4 = true;

      t4 = millis();
    }

    if (msg == "OFF") {

      r4 = false;
    }

    publishState();
  }

  // ==================================================
  // SOS
  // ==================================================
  if (t == "finca/0648/cmd/sos") {

    digitalWrite(LED_SOS, HIGH);

    client.publish(
      "finca/0648/log",
      "SOS ACTIVADO",
      true
    );
  }

  applyRelays();

  digitalWrite(LED_STATUS, LOW);
}

// ======================================================
// 🔄 RECONEXIÓN MQTT
// ======================================================
void reconnect() {

  if (
    !client.connected() &&
    millis() - lastReconnect > 5000
  ) {

    lastReconnect = millis();

    Serial.println("MQTT reconectando...");

    if (
      client.connect(
        "FINCA_ESP",
        mqtt_user,
        mqtt_pass
      )
    ) {

      Serial.println("MQTT OK");

      client.subscribe(
        "finca/0648/cmd/#"
      );

      publishState();
    }
  }
}

// ======================================================
// ⚙️ SETUP
// ======================================================
void setup() {

  Serial.begin(115200);

  pinMode(R1, OUTPUT);
  pinMode(R2, OUTPUT);
  pinMode(R3, OUTPUT);
  pinMode(R4, OUTPUT);

  pinMode(LED_STATUS, OUTPUT);
  pinMode(LED_SOS, OUTPUT);

  // ==================================================
  // ARRANQUE SEGURO
  // ==================================================
  digitalWrite(R1, HIGH);
  digitalWrite(R2, HIGH);
  digitalWrite(R3, HIGH);
  digitalWrite(R4, HIGH);

  delay(2000);

  // ==================================================
  // WIFI
  // ==================================================
  wm.autoConnect("FINCA_SETUP");

  // ==================================================
  // MQTT TLS
  // ==================================================
  espClient.setInsecure();

  client.setServer(
    mqtt_server,
    mqtt_port
  );

  client.setCallback(callback);

  // ==================================================
  // NTP
  // ==================================================
  timeClient.begin();

  // ==================================================
  // SENSOR
  // ==================================================
  dht.begin();
}

// ======================================================
// 🔁 LOOP PRINCIPAL
// ======================================================
void loop() {

  // ==================================================
  // WIFI WATCHDOG
  // ==================================================
  if (WiFi.status() != WL_CONNECTED) {

    wm.autoConnect("FINCA_SETUP");
  }

  // ==================================================
  // MQTT
  // ==================================================
  reconnect();

  client.loop();

  // ==================================================
  // ACTUALIZAR HORA
  // ==================================================
  timeClient.update();

  int h = timeClient.getHours();

  int m = timeClient.getMinutes();

  bool stateChanged = false;

  // ==================================================
  // RELE1 AUTOMÁTICO
  // 18:30 -> 5:30
  // ==================================================
  bool autoR1 = false;

  if (
    h > 18 ||
    (h == 18 && m >= 30) ||
    h < 5 ||
    (h == 5 && m < 30)
  ) {

    autoR1 = true;
  }

  // ==================================================
  // MODO MANUAL 1 HORA
  // ==================================================
  if (
    manualR1 &&
    millis() - tManualR1 < 3600000
  ) {

    // mantener manual

  } else {

    manualR1 = false;

    if (r1 != autoR1) {

      r1 = autoR1;

      stateChanged = true;
    }
  }

  // ==================================================
  // RELE2 -> 10 MIN
  // ==================================================
  if (
    r2 &&
    millis() - t2 > 600000
  ) {

    r2 = false;

    stateChanged = true;
  }

  // ==================================================
  // RELE3 -> 20 SEG
  // ==================================================
  if (
    r3 &&
    millis() - t3 > 20000
  ) {

    r3 = false;

    stateChanged = true;
  }

  // ==================================================
  // RELE4 -> 5 MIN
  // ==================================================
  if (
    r4 &&
    millis() - t4 > 300000
  ) {

    r4 = false;

    stateChanged = true;
  }

  // ==================================================
  // APLICAR ESTADOS
  // ==================================================
  applyRelays();

  // ==================================================
  // PUBLICAR CAMBIOS
  // ==================================================
  if (stateChanged) {

    publishState();
  }

  // ==================================================
  // SENSOR DHT22
  // ==================================================
  if (
    millis() - lastSensor > 10000
  ) {

    float temp =
      dht.readTemperature();

    float hum =
      dht.readHumidity();

    if (!isnan(temp)) {

      client.publish(
        "finca/0648/temperatura",
        String(temp).c_str(),
        true
      );
    }

    if (!isnan(hum)) {

      client.publish(
        "finca/0648/humedad",
        String(hum).c_str(),
        true
      );
    }

    lastSensor = millis();
  }

  yield();
}