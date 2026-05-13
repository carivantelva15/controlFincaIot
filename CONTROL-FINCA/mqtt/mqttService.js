import "react-native-url-polyfill/auto";
import mqtt from "mqtt/dist/mqtt";

const client = mqtt.connect(
  "wss://8669a236a2234c44aacf31ace0907abd.s1.eu.hivemq.cloud:8884/mqtt",
  {
    username: "control-fincaIot",
    password: "Pasocananeo15*",
    reconnectPeriod: 5000,
    clean: true,
  }
);

export default client;