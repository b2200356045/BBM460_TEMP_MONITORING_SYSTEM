#include <Arduino.h>
#include <WiFi.h>

// PubSubClient packet limitini yükselt
#define MQTT_MAX_PACKET_SIZE 1024

// MQTT kütüphanesi ve DHT sensör kütüphanesi
#include <PubSubClient.h>
#include "DHT.h"

// OLED ekran için kütüphaneler
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Hava kalitesi sensörünün bağlı olduğu pini tanımla
#define AIR_SENSOR_PIN 34

//Buzzer pinini tanımla
#define BUZZER_PIN 4

// OLED ekran boyutları ve reset pini
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

// DHT22 data pinini GPIO 15'e bağla
#define DHTPIN 15

// Sensör tipi DHT22
#define DHTTYPE DHT22

// LED'i GPIO 2'ye bağla
#define LED_PIN 2

// Sıcaklık limitleri ve yayın aralığı
const float DEFAULT_WARNING_LIMIT = 30.0;
const float DEFAULT_CRITICAL_LIMIT = 35.0;
const unsigned long DEFAULT_PUBLISH_INTERVAL = 2000;

float warningLimit = DEFAULT_WARNING_LIMIT;
float criticalLimit = DEFAULT_CRITICAL_LIMIT;
unsigned long publishInterval = DEFAULT_PUBLISH_INTERVAL;

// #define WARNING_LIMIT 30.0
// #define CRITICAL_LIMIT 35.0

// Wokwi Wi-Fi bilgisi
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// MQTT broker bilgisi
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;

// MQTT topicleri
const char* dataTopic = "bbm460/yavuzselimcakir/2200356045/tempmonitor/data";
const char* statusTopic = "bbm460/yavuzselimcakir/2200356045/tempmonitor/status";
const char* alertTopic = "bbm460/yavuzselimcakir/2200356045/tempmonitor/alert";
const char* availabilityTopic = "bbm460/yavuzselimcakir/2200356045/tempmonitor/availability";
const char* statsTopic = "bbm460/yavuzselimcakir/2200356045/tempmonitor/stats";
const char* commandTopic = "bbm460/yavuzselimcakir/2200356045/tempmonitor/command";
const char* configTopic = "bbm460/yavuzselimcakir/2200356045/tempmonitor/config";

// Cihaz adı
const char* deviceId = "esp32-temp-monitor-01";

// Nesneleri tanımla
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Sayaçlar
unsigned long lastPublishTime = 0;
int messageCount = 0;
int alertCount = 0;
int reconnectCount = 0;

// Sıcaklık istatistikleri
float minTemperature = 999.0;
float maxTemperature = -999.0;
float totalTemperature = 0.0;
float totalHumidity = 0.0;
float totalHeatIndex = 0.0;
long totalAirQuality = 0;

// Fonksiyon prototipleri
void publishAvailability(const char* state);
void publishStats();
void publishConfig();
void resetStats();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void resetLimits();

// Durum bilgisini belirle
String getStatus(float temperature) {
  // Sıcaklığa göre durum seç
  if (temperature >= criticalLimit) {
    return "CRITICAL";
  }

  if (temperature >= warningLimit) {
    return "WARNING";
  }

  return "NORMAL";
}

// LED'i duruma göre kontrol et
void controlLed(String status) {
  // NORMAL durumda LED kapat
  if (status == "NORMAL") {
    digitalWrite(LED_PIN, LOW);
  }

  // WARNING durumda LED blink yap
  else if (status == "WARNING") {
    digitalWrite(LED_PIN, HIGH);
    delay(250);
    digitalWrite(LED_PIN, LOW);
    delay(250);
  }

  // CRITICAL durumda LED açık kalsın
  else if (status == "CRITICAL") {
    digitalWrite(LED_PIN, HIGH);
  }
}

// Wi-Fi bağlantısını sağla
void connectWiFi() {
  // Wi-Fi bağlantısını başlat
  Serial.print("[WiFi] Connecting");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("[WiFi] Connected");
  Serial.print("[WiFi] IP Address: ");
  Serial.println(WiFi.localIP());
}

// MQTT bağlantısını sağla
void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("[MQTT] Connecting... ");

    reconnectCount++;

    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);

    const char* willPayload = "{\"deviceId\":\"esp32-temp-monitor-01\",\"state\":\"OFFLINE\"}";

    if (client.connect(clientId.c_str(), availabilityTopic, 1, true, willPayload)) {
      Serial.println("connected");
      publishAvailability("ONLINE");
      client.subscribe(commandTopic);
      Serial.println("[MQTT] Subscribed to command topic");
      publishConfig();
      client.publish(statusTopic, "{\"device\":\"esp32-temp-monitor-01\",\"mqtt\":\"CONNECTED\"}");

    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" retrying in 2 seconds");
      delay(2000);
    }
  }
}

// Verileri MQTT üzerinden yayınla
void publishData(float temperature, float humidity, float heatIndex, int airQualityRaw, String airQualityStatus, String status) {
  // JSON veri paketi hazırla
  char payload[350];

  snprintf(
    payload,
    sizeof(payload),
    "{\"deviceId\":\"%s\",\"temperature\":%.2f,\"humidity\":%.2f,\"heatIndex\":%.2f,\"airQualityRaw\":%d,\"airQualityStatus\":\"%s\",\"status\":\"%s\",\"warningLimit\":%.1f,\"criticalLimit\":%.1f,\"ledState\":\"%s\",\"messageCount\":%d,\"uptimeSeconds\":%lu}",
    deviceId,
    temperature,
    humidity,
    heatIndex,
    airQualityRaw,
    airQualityStatus.c_str(),
    status.c_str(),
    warningLimit,
    criticalLimit,
    status == "NORMAL" ? "OFF" : (status == "WARNING" ? "BLINKING" : "ON"),
    messageCount,
    millis() / 1000
  );

  bool published = client.publish(dataTopic, payload);

  if (published) {
    Serial.println("[MQTT] Data published successfully");
  } else {
    Serial.println("[MQTT] Data publish failed");
}
Serial.println(payload);
}

// Durum bilgisini yayınla
void publishStatus(String status) {
  // Kısa sistem durumu gönder
  char payload[180];

  snprintf(
    payload,
    sizeof(payload),
    "{\"deviceId\":\"%s\",\"wifi\":\"CONNECTED\",\"mqtt\":\"CONNECTED\",\"status\":\"%s\",\"uptimeSeconds\":%lu}",
    deviceId,
    status.c_str(),
    millis() / 1000
  );

  bool published = client.publish(statusTopic, payload);

  if (published) {
  Serial.println("[MQTT] Status published successfully");
  } else {
    Serial.println("[MQTT] Status publish failed");
} 
}

// Riskli durumlarda alarm mesajı gönder
void publishAlert(float temperature, float humidity, int airQualityRaw, String airQualityStatus, String status) {
  if (status == "NORMAL" && airQualityStatus != "POOR") {
    return;
  }

  char payload[260];

  snprintf(
    payload,
    sizeof(payload),
    "{\"deviceId\":\"%s\",\"alert\":\"ENVIRONMENT_WARNING\",\"temperature\":%.2f,\"humidity\":%.2f,\"airQualityRaw\":%d,\"airQualityStatus\":\"%s\",\"status\":\"%s\"}",
    deviceId,
    temperature,
    humidity,
    airQualityRaw,
    airQualityStatus.c_str(),
    status.c_str()
  );

  bool published = client.publish(alertTopic, payload);

  if (published) {
    Serial.println("[MQTT] Alert published successfully");
  } else {
    Serial.println("[MQTT] Alert publish failed");
  }
}

// OLED ekranı güncelle
void updateOled(float temperature, float humidity, float heatIndex, int airQualityRaw, String airQualityStatus, String status) {
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("ESP32 Env Monitor");

  display.setCursor(0, 12);
  display.print("Temp: ");
  display.print(temperature, 1);
  display.println(" C");

  display.setCursor(0, 22);
  display.print("Hum: ");
  display.print(humidity, 1);
  display.println(" %");

  display.setCursor(0, 32);
  display.print("Air: ");
  display.print(airQualityStatus);

  display.setCursor(0, 42);
  display.print("Raw: ");
  display.print(airQualityRaw);

  display.setCursor(0, 54);
  display.print("Status: ");
  display.println(status);

  display.display();
}

bool buzzerStarted = false;
// Buzzer'ı duruma göre kontrol et
void controlBuzzer(String status) {
  if (status == "NORMAL") {
    noTone(BUZZER_PIN);
  }

  else if (status == "WARNING") {
    tone(BUZZER_PIN, 500);
    delay(100);
    noTone(BUZZER_PIN);
    delay(100);

    tone(BUZZER_PIN, 500);
    delay(100);
    noTone(BUZZER_PIN);
  }

  else if (status == "CRITICAL") {
    tone(BUZZER_PIN, 1000);
    delay(300);
    noTone(BUZZER_PIN);
  }
}

// İstatistikleri güncelle
void updateStats(float temperature, float humidity, float heatIndex, int airQualityRaw, String status) {
  if (temperature < minTemperature) {
    minTemperature = temperature;
  }

  if (temperature > maxTemperature) {
    maxTemperature = temperature;
  }

  totalTemperature += temperature;
  totalHumidity += humidity;
  totalHeatIndex += heatIndex;
  totalAirQuality += airQualityRaw;

  if (status != "NORMAL") {
    alertCount++;
  }
}

// İstatistikleri MQTT üzerinden yayınla
void publishStats() {
  char payload[450];

  float avgTemperature = 0.0;
  float avgHumidity = 0.0;
  float avgHeatIndex = 0.0;
  float avgAirQuality = 0.0;

  if (messageCount > 0) {
    avgTemperature = totalTemperature / messageCount;
    avgHumidity = totalHumidity / messageCount;
    avgHeatIndex = totalHeatIndex / messageCount;
    avgAirQuality = totalAirQuality / messageCount;
  }

  snprintf(
    payload,
    sizeof(payload),
    "{\"deviceId\":\"%s\",\"minTemperature\":%.2f,\"maxTemperature\":%.2f,\"avgTemperature\":%.2f,\"avgHumidity\":%.2f,\"avgHeatIndex\":%.2f,\"avgAirQuality\":%.2f,\"messageCount\":%d,\"alertCount\":%d,\"reconnectCount\":%d,\"uptimeSeconds\":%lu}",
    deviceId,
    minTemperature,
    maxTemperature,
    avgTemperature,
    avgHumidity,
    avgHeatIndex,
    avgAirQuality,
    messageCount,
    alertCount,
    reconnectCount,
    millis() / 1000
  );

  bool published = client.publish(statsTopic, payload);

  if (published) {
    Serial.println("[MQTT] Stats published successfully");
  } else {
    Serial.println("[MQTT] Stats publish failed");
  }
}

// Aktif ayarları MQTT üzerinden yayınla
void publishConfig() {
  char payload[220];

  snprintf(
    payload,
    sizeof(payload),
    "{\"deviceId\":\"%s\",\"warningLimit\":%.1f,\"criticalLimit\":%.1f,\"publishInterval\":%lu}",
    deviceId,
    warningLimit,
    criticalLimit,
    publishInterval
  );

  bool published = client.publish(configTopic, payload, true);

  if (published) {
    Serial.println("[MQTT] Config published successfully");
  } else {
    Serial.println("[MQTT] Config publish failed");
  }

  Serial.println(payload);
}

// İstatistikleri sıfırlama
void resetStats() {
  messageCount = 0;
  alertCount = 0;

  minTemperature = 999.0;
  maxTemperature = -999.0;

  totalTemperature = 0.0;
  totalHumidity = 0.0;
  totalHeatIndex = 0.0;
  totalAirQuality = 0;

  Serial.println("[COMMAND] Stats reset");
}

// Warning ve critical limitlerini varsayılana döndür
void resetLimits() {
  warningLimit = DEFAULT_WARNING_LIMIT;
  criticalLimit = DEFAULT_CRITICAL_LIMIT;

  Serial.println("[COMMAND] Warning and critical limits reset");
  publishConfig();
}

// Cihazın çevrimiçi durumunu MQTT üzerinden yayınla
void publishAvailability(const char* state) {
  char payload[120];

  snprintf(
    payload,
    sizeof(payload),
    "{\"deviceId\":\"%s\",\"state\":\"%s\",\"uptimeSeconds\":%lu}",
    deviceId,
    state,
    millis() / 1000
  );

  bool published = client.publish(availabilityTopic, payload, true);

  if (published) {
    Serial.print("[MQTT] Availability published: ");
    Serial.println(state);
  } else {
    Serial.println("[MQTT] Availability publish failed");
  }
}

// MQTT komutlarını işleme
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";

  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("[COMMAND] Topic: ");
  Serial.println(topic);

  Serial.print("[COMMAND] Message: ");
  Serial.println(message);

  if (String(topic) != commandTopic) {
    return;
  }

  if (message.startsWith("SET_WARNING:")) {
    float value = message.substring(12).toFloat();

    if (value > 0 && value < criticalLimit) {
      warningLimit = value;
      Serial.print("[COMMAND] Warning limit updated: ");
      Serial.println(warningLimit);
      publishConfig();
    } else {
      Serial.println("[COMMAND] Invalid warning limit");
    }
  }

  else if (message.startsWith("SET_CRITICAL:")) {
    float value = message.substring(13).toFloat();

    if (value > warningLimit) {
      criticalLimit = value;
      Serial.print("[COMMAND] Critical limit updated: ");
      Serial.println(criticalLimit);
      publishConfig();
    } else {
      Serial.println("[COMMAND] Invalid critical limit");
    }
  }

  else if (message.startsWith("SET_INTERVAL:")) {
    unsigned long value = message.substring(13).toInt();

    if (value >= 1000 && value <= 60000) {
      publishInterval = value;
      Serial.print("[COMMAND] Publish interval updated: ");
      Serial.println(publishInterval);
      publishConfig();
    } else {
      Serial.println("[COMMAND] Invalid interval");
    }
  }

  else if (message == "RESET_STATS") {
    resetStats();
    publishStats();
  }
  else if (message == "RESET_LIMITS") {
  resetLimits();
}

  else if (message == "LED_TEST") {
    Serial.println("[COMMAND] LED test started");

    digitalWrite(LED_PIN, HIGH);
    delay(500);
    digitalWrite(LED_PIN, LOW);
  }

  else if (message == "BUZZER_TEST") {
    Serial.println("[COMMAND] Buzzer test started");

    tone(BUZZER_PIN, 1000);
    delay(300);
    noTone(BUZZER_PIN);
  }

  else {
    Serial.println("[COMMAND] Unknown command");
  }
}

// Hava kalitesi durumunu belirle
String getAirQualityStatus(int airValue) {
  if (airValue >= 2731) {
    return "POOR";
  }

  if (airValue >= 1366) {
    return "MODERATE";
  }

  return "GOOD";
}

void setup() {
  // Serial Monitor'u aç
  Serial.begin(115200);

  // LED pinini çıkış yap
  pinMode(LED_PIN, OUTPUT);

  // Başlangıçta LED kapalı olsun
  digitalWrite(LED_PIN, LOW);

  // DHT22'yi başlat
  dht.begin();
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("[OLED] Display failed");
  } else {
    Serial.println("[OLED] Display started");
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("System starting");
    display.display();
}
  pinMode(AIR_SENSOR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println("System started");
  Serial.println("MQTT temperature monitor started");

  // Wi-Fi bağlan
  connectWiFi();

  // MQTT broker ayarla
  client.setServer(mqttServer, mqttPort);
  client.setCallback(mqttCallback);
}

void loop() {
  // Wi-Fi koparsa tekrar bağlan
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Disconnected");
    connectWiFi();
  }

  // MQTT koparsa tekrar bağlan
  if (!client.connected()) {
    reconnectMQTT();
  }

  // MQTT bağlantısını canlı tut
  client.loop();

  // 3 saniyede bir veri gönder
  if (millis() - lastPublishTime >= publishInterval) {
    lastPublishTime = millis();
    messageCount++;

    // Sensör verilerini oku
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    // Hava kalitesi verisini oku
    int airQualityRaw = analogRead(AIR_SENSOR_PIN);
    String airQualityStatus = getAirQualityStatus(airQualityRaw);

    // Okuma hatası varsa geç
    if (isnan(temperature) || isnan(humidity)) {
      Serial.println("[DHT22] Sensor reading failed");
      return;
    }

    // Heat index hesapla
    float heatIndex = dht.computeHeatIndex(temperature, humidity, false);

    // Durumu belirle
    String status = getStatus(temperature);
    updateStats(temperature, humidity, heatIndex, airQualityRaw, status);

    // LED'i duruma göre kontrol et
    controlLed(status);
    controlBuzzer(status);
    updateOled(temperature, humidity, heatIndex, airQualityRaw, airQualityStatus, status);

    Serial.print("[DATA] Temperature: ");
    Serial.print(temperature);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity);
    Serial.print(" % | Heat Index: ");
    Serial.print(heatIndex);
    Serial.print(" C | Air: ");
    Serial.print(airQualityRaw);
    Serial.print(" ");
    Serial.print(airQualityStatus);
    Serial.print(" | Status: ");
    Serial.println(status);

    // MQTT mesajlarını gönder
    publishData(temperature, humidity, heatIndex, airQualityRaw, airQualityStatus, status);
    publishStatus(status);
    publishAlert(temperature, humidity, airQualityRaw, airQualityStatus, status);
    publishStats();

    Serial.println("----------------------------");
  }
}