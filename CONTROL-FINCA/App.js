import React, { useEffect, useState } from "react";
import { View, Text, TouchableOpacity, StyleSheet, ScrollView, SafeAreaView, Vibration } from "react-native";
import client from "./mqtt/mqttService"; 

export default function App() {
  const [reles, setReles] = useState({ r1: false, r2: false, r3: false, r4: false });
  const [data, setData] = useState({ temp: "--", hum: "--" });
  const [online, setOnline] = useState(false);
  
  // --- NUEVO ESTADO PARA SOS ---
  const [sosAlerta, setSosAlerta] = useState(false);

  useEffect(() => {
    client.on("connect", () => {
      console.log("Conectado a HiveMQ");
      setOnline(true);
      
      client.subscribe("finca/0648/estado/#");
      client.subscribe("finca/0648/temperatura");
      client.subscribe("finca/0648/humedad");
      
      // 1. Suscribirse al nuevo tópico de alerta
      client.subscribe("finca/0648/alerta");
      
      client.publish("finca/0648/cmd/status", "GET");
    });

    client.on("offline", () => {
      setOnline(false);
    });

    client.on("error", (err) => {
      setOnline(false);
    });

    client.on("message", (topic, message) => {
      const msg = message.toString().trim().toUpperCase();
      
      // --- LÓGICA DE ALERTA SOS ---
      if (topic === "finca/0648/alerta") {
        if (msg === "SOS_ACTIVO") {
          setSosAlerta(true);
          Vibration.vibrate([500, 500, 500]); // Hace vibrar el celular
        } else if (msg === "SOS_OFF") {
          setSosAlerta(false);
        }
        return; // Salimos para no procesar como relé
      }

      // --- PROCESADOR DE MENSAJES RELÉS ---
      const val = msg === "ON";
      if (topic.includes("rele1")) setReles(p => ({ ...p, r1: val }));
      if (topic.includes("rele2")) setReles(p => ({ ...p, r2: val }));
      if (topic.includes("rele3")) setReles(p => ({ ...p, r3: val }));
      if (topic.includes("rele4")) setReles(p => ({ ...p, r4: val }));
      
      if (topic.includes("temperatura")) setData(p => ({ ...p, temp: msg }));
      if (topic.includes("humedad")) setData(p => ({ ...p, hum: msg }));
    });

    return () => {
      client.removeAllListeners();
    };
  }, []);

  const send = (num, currentState) => {
    if (!online) return;
    const cmd = currentState ? "OFF" : "ON";
    client.publish(`finca/0648/cmd/rele${num}`, cmd, { qos: 1 });
  };

  return (
    <SafeAreaView style={styles.container}>
      <ScrollView>
        <Text style={styles.title}>FINCA LOS PINOS</Text>
        
        {/* BANNER DE EMERGENCIA SOS (Solo aparece si SOS_ACTIVO) */}
        {sosAlerta && (
          <View style={styles.sosBanner}>
            <Text style={styles.sosText}>⚠️ ¡ALERTA SOS ACTIVADA! ⚠️</Text>
            <Text style={styles.sosSubText}>Botón físico presionado en la finca</Text>
          </View>
        )}

        {/* INDICADOR DE ESTADO */}
        <View style={[styles.statusBadge, { backgroundColor: online ? "#1B5E20" : "#B71C1C" }]}>
          <Text style={styles.statusText}>
            {online ? "● SISTEMA EN LÍNEA" : "○ DESCONECTADO (Reintentando...)"}
          </Text>
        </View>

        {/* LECTURA DE SENSORES */}
        <View style={styles.sensorRow}>
          <View style={styles.card}>
            <Text style={styles.cardLabel}>TEMPERATURA</Text>
            <Text style={styles.cardVal}>{data.temp}°C</Text>
          </View>
          <View style={styles.card}>
            <Text style={styles.cardLabel}>HUMEDAD</Text>
            <Text style={styles.cardVal}>{data.hum}%</Text>
          </View>
        </View>

        {/* BOTONES */}
        <TouchableOpacity 
          style={[styles.btn, reles.r1 && styles.on]} 
          onPress={() => send(1, reles.r1)}
        >
          <Text style={styles.btnTxt}>GALLINERO {reles.r1 ? "ON" : "OFF"}</Text>
          <Text style={styles.subTxt}>Auto: 18:30 - 05:30</Text>
        </TouchableOpacity>

        <TouchableOpacity 
          style={[styles.btn, reles.r2 && styles.on]} 
          onPress={() => send(2, reles.r2)}
        >
          <Text style={styles.btnTxt}>LUCES  {reles.r2 ? "ON" : "OFF"}</Text>
          <Text style={styles.subTxt}>Temporizador: 10 min</Text>
        </TouchableOpacity>

        <TouchableOpacity 
          style={[styles.btn, reles.r3 && styles.on]} 
          onPress={() => send(3, reles.r3)}
        >
          <Text style={styles.btnTxt}>RESET CAM {reles.r3 ? "ON" : "OFF"}</Text>
          <Text style={styles.subTxt}>Temporizador: 20 seg</Text>
        </TouchableOpacity>

        <TouchableOpacity 
          style={[styles.btn, reles.r4 && styles.on]} 
          onPress={() => send(4, reles.r4)}
        >
          <Text style={styles.btnTxt}>SIRENA {reles.r4 ? "ON" : "OFF"}</Text>
          <Text style={styles.subTxt}>Temporizador: 2 min</Text>
        </TouchableOpacity>
      </ScrollView>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  container: { flex: 1, backgroundColor: "#000", padding: 20 },
  title: { color: "#FFF", fontSize: 28, fontWeight: "bold", textAlign: "center", marginVertical: 20 },
  
  // ESTILOS SOS
  sosBanner: { backgroundColor: "#B71C1C", padding: 15, borderRadius: 15, marginBottom: 20, borderWidth: 2, borderColor: "#FFF" },
  sosText: { color: "#FFF", fontSize: 20, fontWeight: "bold", textAlign: "center" },
  sosSubText: { color: "#FFF", fontSize: 12, textAlign: "center", marginTop: 5 },

  statusBadge: { padding: 8, borderRadius: 20, alignSelf: 'center', marginBottom: 20, paddingHorizontal: 20 },
  statusText: { color: "#FFF", fontSize: 12, fontWeight: "bold" },
  sensorRow: { flexDirection: 'row', justifyContent: 'space-between', marginBottom: 20 },
  card: { backgroundColor: "#1A1A1A", padding: 15, borderRadius: 12, width: '48%', alignItems: 'center' },
  cardLabel: { color: "#888", fontSize: 10, marginBottom: 5 },
  cardVal: { color: "#FFF", fontSize: 22, fontWeight: "bold" },
  btn: { backgroundColor: "#262626", padding: 20, borderRadius: 15, marginBottom: 15, borderLeftWidth: 5, borderLeftColor: "#444" },
  on: { backgroundColor: "#2E7D32", borderLeftColor: "#4CAF50" },
  btnTxt: { color: "#FFF", fontSize: 18, fontWeight: "bold" },
  subTxt: { color: "#AAA", fontSize: 12, marginTop: 4 },
});