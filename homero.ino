#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

const char* WIFI_SSID     = "iPhone Joci";
const char* WIFI_PASSWORD = "JocOff69";

// Bróker címe
const char* MQTT_BROKER   = "broker.hivemq.com"; 
const int   MQTT_PORT     = 1883;
const char* MQTT_CLIENT_ID = "ESP32_ThermoGuard_Room1";

// MQTT Topic
const char* TOPIC_TELEMETRY = "thermoguard/room1/temperature";
const char* TOPIC_ACTUATOR  = "thermoguard/room1/actuator";

//Hardver és szenzorbellitás

#define DHTPIN   4
#define DHTTYPE  DHT12

const int RELAY_PIN     = 26;
const int LED_GREEN_PIN = 25;
const int LED_RED_PIN   = 27;

const int RELAY_ON  = LOW;
const int RELAY_OFF = HIGH;

//auto működés

const float TEMP_HIGH_THRESHOLD = 28.0; // Bekapcsolási hőfok
const float TEMP_LOW_THRESHOLD  = TEMP_HIGH_THRESHOLD - 2; // Kikapcsolási hőfok

const int FILTER_SIZE = 5;              // Átlag hő ablakszélessége
float tempReadings[FILTER_SIZE];
int readIndex = 0;
bool bufferFilled = false;

bool coolingActive = false;             // Aktuális hűtési állapot
bool manualOverride = false;            // Távoli felülbírálás állapota

// Időzítők
unsigned long lastMeasureTime = 0;
const unsigned long MEASURE_INTERVAL = 5000;  // 5 mp mérés

unsigned long lastPublishTime = 0;
const unsigned long PUBLISH_INTERVAL = 10000; // 10 mp MQTT küldés

unsigned long lastReconnectAttempt = 0;

// Objektumok példányosítása
DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Relé + LED fizikai kapcsolása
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

// Átlag hő számítása  mérési zajok szűrésére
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

// Bejövő MQTT parancsok feldolgozása
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.print("MQTT parancs erkezett [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  // Dashboardról küldhető parancsok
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

// Nem blokkoló Wifi és MQTT újracsatlakozás
void handleNetwork() {
  if (WiFi.status() != WL_CONNECTED) {
    return; // Ha nincs Wifi, nem blokkoljuk a lokális hűtésvezérlést
  }

  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > 5000) {
      lastReconnectAttempt = now;
      Serial.print("Kapcsolodas az MQTT brokerhez ");
      if (mqttClient.connect(MQTT_CLIENT_ID)) {
        Serial.println("Csatlakozva");
        mqttClient.subscribe(TOPIC_ACTUATOR);
      } else {
        Serial.print("Hiba, kód: ");
        Serial.println(mqttClient.state());
      }
    }
  } else {
    mqttClient.loop();
  }
}

void setup() {
  Serial.begin(115200);
  
  // Kimenetek inicializálása
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  
  // Alapállapot: hűtés kikapcsolva, zöld LED 
  setCoolingState(false);

  // Szenzor indítása
  dht.begin();

  // Wifi indítása 
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Csatlakozás");

  // MQTT kliens beállítása
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
}

// Ami lefut 

void loop() {
  unsigned long currentMillis = millis();

  // Hálózati kapcsolat fenntartása a háttérben
  handleNetwork();

  // Mérés és döntéshozatal 5 másodpercenként
  if (currentMillis - lastMeasureTime >= MEASURE_INTERVAL) {
    lastMeasureTime = currentMillis;

    float rawTemp = dht.readTemperature();

    if (isnan(rawTemp)) {
      Serial.println("Hiba: Nem sikerult olvasni a DHT22 szenzort!");
      return;
    }

    float filteredTemp = getFilteredTemperature(rawTemp);

    Serial.print("Nyers homerseklet: ");
    Serial.print(rawTemp);
    Serial.print(" °C | Szurt (mozgoatlag): ");
    Serial.print(filteredTemp);
    Serial.println(" °C");

    // Lokális szabály alkalmazása
    if (!manualOverride) {
      if (!coolingActive && filteredTemp > TEMP_HIGH_THRESHOLD) {
        Serial.println("RIASZTAS: Homerseklet 28°C felett! Hutes BEKAPCSOLVA.");
        setCoolingState(true);
      } 
      else if (coolingActive && filteredTemp < TEMP_LOW_THRESHOLD) {
        Serial.println("NORMAL: Homerseklet 26°C alatt! Hutes KIKAPCSOLVA.");
        setCoolingState(false);
      }
    }

    // Adat küldése MQTT-re 10 másodpercenként ha van kapcsolat
    if (currentMillis - lastPublishTime >= PUBLISH_INTERVAL) {
      lastPublishTime = currentMillis;

      if (mqttClient.connected()) {
        // JSON payload összeállítása
        char payload[128];
        snprintf(payload, sizeof(payload), 
                 "{\"temperature\": %.2f, \"cooling\": %s, \"mode\": \"%s\"}", 
                 filteredTemp, 
                 coolingActive ? "true" : "false",
                 manualOverride ? "MANUAL" : "AUTO");

        mqttClient.publish(TOPIC_TELEMETRY, payload);
        Serial.print("MQTT elkuldve: ");
        Serial.println(payload);
      } else {
        Serial.println("Offline uzemmod: Lokalisan mukodik, varakozas a halozatra...");
      }
    }
  }
}