#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include "secrets.h"

// ==========================================
// 1. MQTT TOPICOK ÉS HARDVER PINOK
// ==========================================
const char* TOPIC_TELEMETRY = "thermoguard/room1/temperature";
const char* TOPIC_ACTUATOR  = "thermoguard/room1/actuator";

#define DHTPIN   4
// Megjegyzés: Egyes DHT12 modulok az Adafruit könyvtárban DHT11/DHT22 protokollal olvashatók
#define DHTTYPE  DHT12

const int RELAY_PIN     = 26;
const int LED_GREEN_PIN = 25;
const int LED_RED_PIN   = 27;

// Active LOW relé modul beállítása
const int RELAY_ON  = LOW;
const int RELAY_OFF = HIGH;

// ==========================================
// 2. AUTOMATIZÁLÁSI ÉS SZŰRÉSI PARAMÉTEREK
// ==========================================
const float TEMP_HIGH_THRESHOLD = 28.0; // Bekapcsolási küszöb (°C)
const float TEMP_LOW_THRESHOLD  = 26.0; // Kikapcsolási küszöb - hiszterézis (°C)

const int FILTER_SIZE = 5;
float tempReadings[FILTER_SIZE];
int readIndex = 0;
bool bufferFilled = false;

bool coolingActive = false;
bool manualOverride = false;

// ==========================================
// 3. OFFLINE TELEMETRIA PUFFER (KÖRKÖRÖS)
// ==========================================
struct TelemetryRecord {
  float temperature;
  bool cooling;
  bool manual;
  unsigned long ageSeconds;
};

const int OFFLINE_BUFFER_SIZE = 50;
TelemetryRecord offlineBuffer[OFFLINE_BUFFER_SIZE];
int offlineHead = 0;
int offlineTail = 0;
int offlineCount = 0;

// Időzítők (nem blokkoló működéshez)
unsigned long lastMeasureTime = 0;
const unsigned long MEASURE_INTERVAL = 5000;

unsigned long lastPublishTime = 0;
const unsigned long PUBLISH_INTERVAL = 10000;

unsigned long lastReconnectAttempt = 0;

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ==========================================
// SEGÉDFÜGGVÉNYEK
// ==========================================

void setCoolingState(bool state) {
  coolingActive = state;
  if (coolingActive) {
    digitalWrite(RELAY_PIN, RELAY_ON);
    digitalWrite(LED_RED_PIN, HIGH);
    digitalWrite(LED_GREEN_PIN, LOW);
  } else {
    digitalWrite(RELAY_PIN, RELAY_OFF);
    digitalWrite(LED_RED_PIN, LOW);
    digitalWrite(LED_GREEN_PIN, HIGH);
  }
}

float getFilteredTemperature(float newReading) {
  tempReadings[readIndex] = newReading;
  readIndex = (readIndex + 1) % FILTER_SIZE;
  if (readIndex == 0) bufferFilled = true;

  int count = bufferFilled ? FILTER_SIZE : readIndex;
  float sum = 0.0;
  for (int i = 0; i < count; i++) {
    sum += tempReadings[i];
  }
  return sum / count;
}

// Offline mérés mentése a pufferbe
void enqueueOfflineData(float temp, bool cooling, bool manual) {
  offlineBuffer[offlineTail] = { temp, cooling, manual, millis() / 1000 };
  offlineTail = (offlineTail + 1) % OFFLINE_BUFFER_SIZE;
  if (offlineCount < OFFLINE_BUFFER_SIZE) {
    offlineCount++;
  } else {
    // Ha megtelt a puffer, a legrégebbi elemet felülírjuk
    offlineHead = (offlineHead + 1) % OFFLINE_BUFFER_SIZE;
  }
  Serial.print("Offline pufferbe mentve. Tarolt elemek: ");
  Serial.println(offlineCount);
}

// Pufferelt adatok szinkronizálása az MQTT kapcsolat helyreállásakor
void flushOfflineBuffer() {
  while (offlineCount > 0 && mqttClient.connected()) {
    TelemetryRecord rec = offlineBuffer[offlineHead];
    char payload[160];
    snprintf(payload, sizeof(payload),
             "{"temperature": %.2f, "cooling": %s, "mode": "%s", "buffered": true}",
             rec.temperature,
             rec.cooling ? "true" : "false",
             rec.manual ? "MANUAL" : "AUTO");

    if (mqttClient.publish(TOPIC_TELEMETRY, payload)) {
      offlineHead = (offlineHead + 1) % OFFLINE_BUFFER_SIZE;
      offlineCount--;
      Serial.print("Pufferelt adat szinkronizalva: ");
      Serial.println(payload);
    } else {
      break;
    }
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.print("MQTT parancs erkezett [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  if (String(topic) == TOPIC_ACTUATOR) {
    if (message == "ON") {
      manualOverride = true;
      setCoolingState(true);
    } else if (message == "OFF") {
      manualOverride = true;
      setCoolingState(false);
    } else if (message == "AUTO") {
      manualOverride = false;
      Serial.println("Visszateres automatikus (Edge) modba.");
    }
  }
}

void handleNetwork() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > 5000) {
      lastReconnectAttempt = now;
      Serial.print("Kapcsolodas az MQTT brokerhez... ");
      if (mqttClient.connect(MQTT_CLIENT_ID)) {
        Serial.println("Sikeres!");
        mqttClient.subscribe(TOPIC_ACTUATOR);
        flushOfflineBuffer(); // Kapcsolat helyreállásakor azonnali szinkronizálás
      } else {
        Serial.print("Hiba, kod: ");
        Serial.println(mqttClient.state());
      }
    }
  } else {
    mqttClient.loop();
  }
}

// ==========================================
// SETUP ÉS LOOP
// ==========================================

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);

  setCoolingState(false);
  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Wi-Fi csatlakozas elinditva...");

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
}

void loop() {
  unsigned long currentMillis = millis();

  handleNetwork();

  if (currentMillis - lastMeasureTime >= MEASURE_INTERVAL) {
    lastMeasureTime = currentMillis;

    float rawTemp = dht.readTemperature();

    if (isnan(rawTemp)) {
      Serial.println("Hiba: Nem sikerult olvasni a DHT szenzort!");
      return;
    }

    float filteredTemp = getFilteredTemperature(rawTemp);

    Serial.print("Nyers homerseklet: ");
    Serial.print(rawTemp);
    Serial.print(" °C | Szurt (mozgoatlag): ");
    Serial.print(filteredTemp);
    Serial.println(" °C");

    if (!manualOverride) {
      if (!coolingActive && filteredTemp > TEMP_HIGH_THRESHOLD) {
        Serial.println("RIASZTAS: Homerseklet 28°C felett! Hutes BEKAPCSOLVA.");
        setCoolingState(true);
      } else if (coolingActive && filteredTemp < TEMP_LOW_THRESHOLD) {
        Serial.println("NORMAL: Homerseklet 26°C alatt! Hutes KIKAPCSOLVA.");
        setCoolingState(false);
      }
    }

    if (currentMillis - lastPublishTime >= PUBLISH_INTERVAL) {
      lastPublishTime = currentMillis;

      if (mqttClient.connected()) {
        if (offlineCount > 0) {
          flushOfflineBuffer();
        }
        char payload[128];
        snprintf(payload, sizeof(payload),
                 "{"temperature": %.2f, "cooling": %s, "mode": "%s"}",
                 filteredTemp,
                 coolingActive ? "true" : "false",
                 manualOverride ? "MANUAL" : "AUTO");

        mqttClient.publish(TOPIC_TELEMETRY, payload);
        Serial.print("MQTT elkuldve: ");
        Serial.println(payload);
      } else {
        Serial.println("Offline uzemmod: Lokalisan mukodik, adat pufferelve...");
        enqueueOfflineData(filteredTemp, coolingActive, manualOverride);
      }
    }
  }
}
