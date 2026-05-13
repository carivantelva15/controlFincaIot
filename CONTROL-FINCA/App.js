import React, { useEffect, useState } from "react";

import {
  View,
  Text,
  TouchableOpacity,
  StyleSheet,
  ScrollView,
} from "react-native";

import client from "./mqtt/mqttService";

export default function App() {

  // ==================================================
  // ESTADOS RELES
  // ==================================================

  const [r1, setR1] = useState(false);
  const [r2, setR2] = useState(false);
  const [r3, setR3] = useState(false);
  const [r4, setR4] = useState(false);

  // ==================================================
  // SENSORES
  // ==================================================

  const [temp, setTemp] = useState("--");
  const [hum, setHum] = useState("--");

  // ==================================================
  // MQTT STATUS
  // ==================================================

  const [online, setOnline] = useState(false);

  // ==================================================
  // MQTT
  // ==================================================

  useEffect(() => {

    // -----------------------------
    // CONNECT
    // -----------------------------
    client.on("connect", () => {

      console.log("MQTT conectado");

      setOnline(true);

      client.subscribe("finca/0648/#");
    });

    // -----------------------------
    // OFFLINE
    // -----------------------------
    client.on("offline", () => {

      console.log("MQTT offline");

      setOnline(false);
    });

    // -----------------------------
    // MESSAGE
    // -----------------------------
    client.on("message", (topic, message) => {

      const msg = message.toString().trim();

      console.log(topic, msg);

      // =====================================
      // RELE 1
      // =====================================
      if (topic === "finca/0648/estado/rele1") {
        setR1(msg === "ON");
      }

      // =====================================
      // RELE 2
      // =====================================
      if (topic === "finca/0648/estado/rele2") {
        setR2(msg === "ON");
      }

      // =====================================
      // RELE 3
      // =====================================
      if (topic === "finca/0648/estado/rele3") {
        setR3(msg === "ON");
      }

      // =====================================
      // RELE 4
      // =====================================
      if (topic === "finca/0648/estado/rele4") {
        setR4(msg === "ON");
      }

      // =====================================
      // TEMPERATURA
      // =====================================
      if (topic === "finca/0648/temperatura") {
        setTemp(msg);
      }

      // =====================================
      // HUMEDAD
      // =====================================
      if (topic === "finca/0648/humedad") {
        setHum(msg);
      }

    });

    // =====================================
    // CLEANUP
    // =====================================
    return () => {

      client.removeAllListeners("message");
      client.removeAllListeners("connect");
      client.removeAllListeners("offline");
    };

  }, []);

  // ==================================================
  // PUBLICAR MQTT
  // ==================================================

  const send = (topic, value) => {

    console.log("SEND:", topic, value);

    client.publish(topic, value);
  };

  // ==================================================
  // UI
  // ==================================================

  return (

    <ScrollView style={styles.container}>

      {/* TITLE */}

      <Text style={styles.title}>
        CONTROL FINCA
      </Text>

      {/* STATUS */}

      <Text style={styles.status}>
        {online ? "🟢 ONLINE" : "🔴 OFFLINE"}
      </Text>

      {/* SENSORES */}

      <View style={styles.sensorBox}>

        <Text style={styles.sensor}>
          🌡 Temperatura: {temp} °C
        </Text>

        <Text style={styles.sensor}>
          💧 Humedad: {hum} %
        </Text>

      </View>

      {/* ========================================= */}
      {/* RELE 1 */}
      {/* ========================================= */}

      <TouchableOpacity
        style={[
          styles.button,
          r1 && styles.on
        ]}
        onPress={() =>
          send(
            "finca/0648/cmd/rele1",
            r1 ? "OFF" : "ON"
          )
        }
      >

        <Text style={styles.text}>
          GALLINERO {r1 ? "ON" : "OFF"}
        </Text>

      </TouchableOpacity>

      {/* ========================================= */}
      {/* RELE 2 */}
      {/* ========================================= */}

      <TouchableOpacity
        style={[
          styles.button,
          r2 && styles.on
        ]}
        onPress={() => {

          // SI ESTA APAGADO -> ON
          if (!r2) {

            send(
              "finca/0648/cmd/rele2",
              "ON"
            );

          } else {

            // SI ESTA ENCENDIDO -> OFF
            send(
              "finca/0648/cmd/rele2",
              "OFF"
            );
          }
        }}
      >

        <Text style={styles.text}>
          REFLECTORES {r2 ? "ON" : "OFF"}
        </Text>

      </TouchableOpacity>

      {/* ========================================= */}
      {/* RELE 3 */}
      {/* ========================================= */}

      <TouchableOpacity
        style={[
          styles.button,
          r3 && styles.on
        ]}
        onPress={() =>
          send(
            "finca/0648/cmd/rele3",
            "ON"
          )
        }
      >

        <Text style={styles.text}>
          RESET CAMARA 
        </Text>

      </TouchableOpacity>

      {/* ========================================= */}
      {/* RELE 4 */}
      {/* ========================================= */}

      <TouchableOpacity
        style={[
          styles.button,
          r4 && styles.on
        ]}
        onPress={() => {

          if (!r4) {

            send(
              "finca/0648/cmd/rele4",
              "ON"
            );

          } else {

            send(
              "finca/0648/cmd/rele4",
              "OFF"
            );
          }
        }}
      >

        <Text style={styles.text}>
          SIRENA {r4 ? "ON" : "OFF"}
        </Text>

      </TouchableOpacity>

      {/* ========================================= */}
      {/* SOS */}
      {/* ========================================= */}

      <TouchableOpacity
        style={styles.sos}
        onPress={() =>
          send(
            "finca/0648/cmd/sos",
            "ON"
          )
        }
      >

        <Text style={styles.sosText}>
          SOS
        </Text>

      </TouchableOpacity>

    </ScrollView>
  );
}

// ======================================================
// STYLES
// ======================================================

const styles = StyleSheet.create({

  container: {
    flex: 1,
    backgroundColor: "#111",
    paddingTop: 60,
    paddingHorizontal: 20,
  },

  title: {
    fontSize: 28,
    color: "#fff",
    fontWeight: "bold",
    marginBottom: 10,
  },

  status: {
    color: "#aaa",
    marginBottom: 20,
    fontSize: 16,
  },

  sensorBox: {
    backgroundColor: "#222",
    padding: 15,
    borderRadius: 10,
    marginBottom: 20,
  },

  sensor: {
    color: "#fff",
    fontSize: 18,
    marginBottom: 5,
  },

  button: {
    backgroundColor: "#333",
    padding: 18,
    borderRadius: 10,
    marginBottom: 12,
    alignItems: "center",
  },

  on: {
    backgroundColor: "green",
  },

  text: {
    color: "#fff",
    fontSize: 18,
    fontWeight: "bold",
  },

  sos: {
    backgroundColor: "red",
    padding: 22,
    borderRadius: 15,
    marginTop: 25,
    marginBottom: 60,
    alignItems: "center",
  },

  sosText: {
    color: "#fff",
    fontSize: 24,
    fontWeight: "bold",
  },
});