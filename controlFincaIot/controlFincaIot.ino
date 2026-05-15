#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <DHT.h>

// ==========================================
// CONFIGURACIÓN MQTT Y RED
// ==========================================
const char* mqtt_server = "8669a236a2234c44aacf31ace0907abd.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_user = "control-fincaIot";
const char* mqtt_pass = "Pasocananeo15*";

WiFiClientSecure espClient;
PubSubClient client(espClient);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -18000); 
DHT dht(D7, DHT11);

// ==========================================
// PINES Y VARIABLES
// ==========================================

#define BOTON_SOS D3
unsigned long t_sos = 0;
unsigned long t_ultimo_envio = 0;
bool sos_activo = false;
int envios_realizados = 0; // Contador para las 3 veces


#define R1 D1 
#define R2 D2 
#define R3 D5 
#define R4 D6 

bool r1, r2, r3, r4;
unsigned long t1_manual = 0; 
unsigned long t2 = 0, t3 = 0, t4 = 0;
unsigned long lastSensor = 0;

// VARIABLE CLAVE PARA CORREGIR TU ERROR:
bool r1_ya_actualizado = false; 

void sendStatus() {
  client.publish("finca/0648/estado/rele1", r1 ? "ON" : "OFF");
  client.publish("finca/0648/estado/rele2", r2 ? "ON" : "OFF");
  client.publish("finca/0648/estado/rele3", r3 ? "ON" : "OFF");
  client.publish("finca/0648/estado/rele4", r4 ? "ON" : "OFF");
  Serial.println(">>> Estados sincronizados con la App");
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  String t = String(topic);

  Serial.printf("\n[MQTT] Tópico: %s | Mensaje: %s\n", t.c_str(), msg.c_str());

  if (t == "finca/0648/cmd/status") {
    sendStatus();
    return;
  }

  if (t == "finca/0648/cmd/rele1") {
    r1 = (msg == "ON");
    t1_manual = millis(); 
    if (t1_manual == 0) t1_manual = 1; 
    r1_ya_actualizado = false; // Permitimos que el horario vuelva a actuar tras el bypass
  } 
  else if (t == "finca/0648/cmd/rele2") { r2 = (msg == "ON"); t2 = r2 ? millis() : 0; }
  else if (t == "finca/0648/cmd/rele3") { r3 = (msg == "ON"); t3 = r3 ? millis() : 0; }
  else if (t == "finca/0648/cmd/rele4") { r4 = (msg == "ON"); t4 = r4 ? millis() : 0; }

  digitalWrite(R1, r1 ? LOW : HIGH);
  digitalWrite(R2, r2 ? LOW : HIGH);
  digitalWrite(R3, r3 ? LOW : HIGH);
  digitalWrite(R4, r4 ? LOW : HIGH);
  sendStatus();
}

void setup() {
  Serial.begin(115200);
  pinMode(R1, OUTPUT); digitalWrite(R1, HIGH);
  pinMode(R2, OUTPUT); digitalWrite(R2, HIGH);
  pinMode(R3, OUTPUT); digitalWrite(R3, HIGH);
  pinMode(R4, OUTPUT); digitalWrite(R4, HIGH);

  pinMode(BOTON_SOS, INPUT_PULLUP); // El pin estará en HIGH y bajará a LOW al oprimir

  WiFiManager wm;
  wm.autoConnect("FINCA_CONFIG_AP");

  espClient.setInsecure();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  timeClient.begin();
  dht.begin();
}

void loop() {
  if (!client.connected()) {
    if (client.connect("ESP_FINCA_0648", mqtt_user, mqtt_pass)) {
      client.subscribe("finca/0648/cmd/#");
      sendStatus();
    } else {
      delay(5000);
      return;
    }
  }
  client.loop();
  timeClient.update();

  unsigned long now = millis();
  int h = timeClient.getHours();
  int m = timeClient.getMinutes();

  // --- LÓGICA R1: CORRECCIÓN DE ENVÍO CONSTANTE ---
  int minutosActuales = (h * 60) + m;
  int inicioRef = (18 * 60) + 30; // 18:30 aqui puedo cambiar el horario de encendido
  int finRef = (5* 60) + 30;    // 05:30, aqui cambio el horario de apagado

  bool enHorario = (minutosActuales >= inicioRef || minutosActuales < finRef);
  
  // Verificamos el bypass manual
  if (t1_manual == 0 || (now - t1_manual > 300000)) {
    // Si el estado actual es diferente al que debería ser por horario
    if (r1 != enHorario) {
      r1 = enHorario;
      digitalWrite(R1, r1 ? LOW : HIGH);
      
      // SOLO enviamos por MQTT cuando hay un cambio real de estado
      client.publish("finca/0648/estado/rele1", r1 ? "ON" : "OFF");
      Serial.printf("[AUTO] R1 cambiado a %s por horario.\n", r1 ? "ON" : "OFF");
      
      t1_manual = 0; 
    }
  }

  // --- LÓGICA TEMPORIZADORES R2, R3, R4 (Sin cambios) ---
  if (r2 && (now - t2 > 600000)) { r2 = false; digitalWrite(R2, HIGH); client.publish("finca/0648/estado/rele2", "OFF"); t2 = 0; }
  if (r3 && (now - t3 > 20000))  { r3 = false; digitalWrite(R3, HIGH); client.publish("finca/0648/estado/rele3", "OFF"); t3 = 0; }
  if (r4 && (now - t4 > 120000)) { r4 = false; digitalWrite(R4, HIGH); client.publish("finca/0648/estado/rele4", "OFF"); t4 = 0; }

  // --- ENVÍO DE SENSORES (Cada 30 seg) ---
  if (now - lastSensor > 30000) {
    client.publish("finca/0648/temperatura", String(dht.readTemperature()).c_str());
    client.publish("finca/0648/humedad", String(dht.readHumidity()).c_str());
    lastSensor = now;
  }


  // --- SISTEMA SOS (Independiente) ---

// --- SISTEMA SOS: ENVÍO TRIPLE ---

// 1. Detectar pulsación inicial
if (digitalRead(BOTON_SOS) == LOW && !sos_activo) {
  sos_activo = true;
  t_sos = millis();          // Inicio del minuto de alerta
  t_ultimo_envio = millis(); // Tiempo para el primer envío inmediato
  envios_realizados = 0;     // Reiniciamos el contador
  Serial.println("\n[ALERTA] !!! BOTÓN SOS PRESIONADO !!!");
}

// 2. Lógica de los 3 envíos (con ráfaga cada 500ms para asegurar)
if (sos_activo && envios_realizados < 3) {
  if (millis() - t_ultimo_envio >= 2500) { // Espera medio segundo entre ráfagas
    client.publish("finca/0648/alerta", "SOS_ACTIVO");
    envios_realizados++;
    t_ultimo_envio = millis();
    
    // Ver en el monitor serie
    Serial.printf("[MQTT] Enviando alerta SOS (%d/3)...\n", envios_realizados);
  }
}

// 3. Finalizar la alerta después de 1 minuto
if (sos_activo && (millis() - t_sos > 60000)) {
  sos_activo = false;
  client.publish("finca/0648/alerta", "SOS_OFF");
  Serial.println("[INFO] Sistema SOS: Alerta finalizada en App y ESP.");
}
}