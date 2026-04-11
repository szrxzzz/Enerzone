#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
// WiFi Configuration
const char* ssid = "ESPV1";
const char* password = "chickenrice";
// MQTT Configuration
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;
const char* mqtt_topic = "aegis_ai_v8/quadrant_status";

WiFiClient espClient;
PubSubClient client(espClient);

// Pin Mappings for ESP32
const int pinQ1 = 23; 
const int pinQ2 = 25; 
const int pinQ3 = 18; 
const int pinQ4 = 19; 
const int btnQ3 = 26; // Button for Q3 toggle
const int btnQ4 = 27; // Button for Q4 toggle

// MQTT Configuration
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;

// MQTT Topics
const char* mqtt_topic_status = "aegis_ai_v8/quadrant_status";
const char* mqtt_q3_override = "aegis_ai_v8/q3_override";
const char* mqtt_q4_override = "aegis_ai_v8/q4_override";

bool lastBtnState3 = HIGH;
bool lastBtnState4 = HIGH;

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected");
}

void callback(char* topic, byte* payload, unsigned int length) {
  String messageTemp;
  for (int i = 0; i < length; i++) {
    messageTemp += (char)payload[i];
  }
  
  StaticJsonDocument<200> doc;
  deserializeJson(doc, messageTemp);

  digitalWrite(pinQ1, (int)doc["Q1"] == 1 ? LOW : HIGH);
  digitalWrite(pinQ2, (int)doc["Q2"] == 1 ? LOW : HIGH);
  digitalWrite(pinQ3, (int)doc["Q3"] == 1 ? LOW : HIGH);
  digitalWrite(pinQ4, (int)doc["Q4"] == 1 ? LOW : HIGH);
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "ESP32Client-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
      client.subscribe(mqtt_topic_status);
    } else {
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(pinQ1, OUTPUT);
  pinMode(pinQ2, OUTPUT);
  pinMode(pinQ3, OUTPUT);
  pinMode(pinQ4, OUTPUT);
  pinMode(btnQ3, INPUT_PULLUP);
  pinMode(btnQ4, INPUT_PULLUP);

  digitalWrite(pinQ1, HIGH);
  digitalWrite(pinQ2, HIGH);
  digitalWrite(pinQ3, HIGH);
  digitalWrite(pinQ4, HIGH);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Handle Physical Button Toggle for Q3
  bool currentBtnState3 = digitalRead(btnQ3);
  if (currentBtnState3 == LOW && lastBtnState3 == HIGH) {
    Serial.println("Button Q3 Pressed -> Sending TOGGLE");
    client.publish(mqtt_q3_override, "TOGGLE");
    delay(200); 
  }
  lastBtnState3 = currentBtnState3;

  // Handle Physical Button Toggle for Q4
  bool currentBtnState4 = digitalRead(btnQ4);
  if (currentBtnState4 == LOW && lastBtnState4 == HIGH) {
    Serial.println("Button Q4 Pressed -> Sending TOGGLE");
    client.publish(mqtt_q4_override, "TOGGLE");
    delay(200); 
  }
  lastBtnState4 = currentBtnState4;
}