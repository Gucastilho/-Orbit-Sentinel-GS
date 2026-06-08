#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

const char* WIFI_SSID   = "Wokwi-GUEST";
const char* WIFI_PASS   = "";

const char* MQTT_BROKER = "fa933dab62be4a218a760c8c0efde378.s1.eu.hivemq.cloud";
const int   MQTT_PORT   = 8883;
const char* MQTT_USER   = "gsiot";
const char* MQTT_PASS_  = "Gsiot123";
const char* DEVICE_ID   = "orbit-esp32-v5";

#define TOPIC_STATUS "orbit-sentinel/status"

#define PIN_DHT    4
#define PIN_MQ2    34
#define PIN_LED_G  25
#define PIN_LED_Y  26
#define PIN_LED_R  27
#define PIN_BUZZER 14

#define TEMP_ATENCAO   30.0f
#define TEMP_PERIGO    40.0f
#define UMID_ATENCAO   40.0f
#define UMID_PERIGO    20.0f
#define FUMACA_ATENCAO 300
#define FUMACA_PERIGO  700

#define INTERVALO_MS   5000UL

WiFiClientSecure espClient;
PubSubClient     mqtt(espClient);

unsigned long tsUltima  = 0;
unsigned long tsLastPing = 0;

bool lerDHT22(float &temp, float &umid) {
  uint8_t dados[5] = {0, 0, 0, 0, 0};

  pinMode(PIN_DHT, OUTPUT);
  digitalWrite(PIN_DHT, LOW);
  delay(1);
  digitalWrite(PIN_DHT, HIGH);
  pinMode(PIN_DHT, INPUT_PULLUP);

  unsigned long t;
  t = micros(); while (digitalRead(PIN_DHT) == HIGH) { if (micros()-t > 200) return false; }
  t = micros(); while (digitalRead(PIN_DHT) == LOW)  { if (micros()-t > 200) return false; }
  t = micros(); while (digitalRead(PIN_DHT) == HIGH) { if (micros()-t > 200) return false; }

  for (int i = 0; i < 40; i++) {
    t = micros(); while (digitalRead(PIN_DHT) == LOW)  { if (micros()-t > 100) return false; }
    t = micros(); while (digitalRead(PIN_DHT) == HIGH) { if (micros()-t > 100) return false; }
    dados[i/8] <<= 1;
    if ((micros()-t) > 40) dados[i/8] |= 1;
  }

  if (dados[4] != ((dados[0]+dados[1]+dados[2]+dados[3]) & 0xFF)) return false;
  umid = ((dados[0]<<8)|dados[1]) * 0.1f;
  temp = (((dados[2]&0x7F)<<8)|dados[3]) * 0.1f;
  if (dados[2] & 0x80) temp = -temp;
  return true;
}

const char* nivelTemp(float t) {
  if (t >= TEMP_PERIGO)  return "PERIGO";
  if (t >= TEMP_ATENCAO) return "ATENCAO";
  return "SEGURO";
}
const char* nivelUmid(float u) {
  if (u < UMID_PERIGO)   return "PERIGO";
  if (u < UMID_ATENCAO)  return "ATENCAO";
  return "SEGURO";
}
const char* nivelFumaca(int f) {
  if (f > FUMACA_PERIGO)  return "PERIGO";
  if (f > FUMACA_ATENCAO) return "ATENCAO";
  return "SEGURO";
}
int nivelNum(const char* n) {
  if (strcmp(n, "PERIGO")  == 0) return 2;
  if (strcmp(n, "ATENCAO") == 0) return 1;
  return 0;
}

void acionarAtuadores(int nivel) {
  digitalWrite(PIN_LED_G, nivel == 0 ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, nivel == 1 ? HIGH : LOW);
  digitalWrite(PIN_LED_R, nivel == 2 ? HIGH : LOW);
  if (nivel == 2) {
    for (int i = 0; i < 400; i++) {
      digitalWrite(PIN_BUZZER, HIGH); delayMicroseconds(500);
      digitalWrite(PIN_BUZZER, LOW);  delayMicroseconds(500);
    }
  } else {
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void conectarWifi() {
  Serial.printf("[WiFi] Conectando a '%s'", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 30) {
    delay(500); Serial.print("."); tries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Conectado! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n[WiFi] FALHA");
  }
}

void reconnectMQTT() {
  int tries = 0;
  while (!mqtt.connected() && tries < 5) {
    Serial.print("[MQTT] Conectando ao HiveMQ...");
    String cid = String(DEVICE_ID) + "-" + String(random(0xFFFF), HEX);
    if (mqtt.connect(cid.c_str(), MQTT_USER, MQTT_PASS_)) {
      Serial.println(" conectado!");
      char onlineMsg[80];
      snprintf(onlineMsg, sizeof(onlineMsg),
        "{\"device_id\":\"%s\",\"status\":\"online\"}", DEVICE_ID);
      mqtt.publish(TOPIC_STATUS, onlineMsg, true);
    } else {
      Serial.printf(" falhou rc=%d. Tentando em 3s\n", mqtt.state());
      delay(3000);
      tries++;
    }
  }
}

void publicarStatus(float temp, float umid, int fumaca, const char* nivel) {
  char buf[240];
  snprintf(buf, sizeof(buf),
    "{\"temperatura\":%.0f,\"umidade\":%.0f,\"fumaca\":%d,"
    "\"nivel\":\"%s\",\"device_id\":\"%s\",\"ts\":%lu}",
    temp, umid, fumaca, nivel, DEVICE_ID, millis());
  bool ok = mqtt.publish(TOPIC_STATUS, buf);
  Serial.printf("[PUB] status -> %s %s\n", buf, ok ? "OK" : "FALHOU");
}

void mqttCallback(char* topic, byte* payload, unsigned int len) {
  String msg;
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  Serial.printf("[MQTT RX] %s -> %s\n", topic, msg.c_str());
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n╔══════════════════════════════╗");
  Serial.println("║  ORBIT SENTINEL v5.0         ║");
  Serial.println("║  PubSubClient + TLS          ║");
  Serial.println("╚══════════════════════════════╝");

  pinMode(PIN_LED_G,  OUTPUT);
  pinMode(PIN_LED_Y,  OUTPUT);
  pinMode(PIN_LED_R,  OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  digitalWrite(PIN_LED_G, HIGH); delay(300); digitalWrite(PIN_LED_G, LOW);
  digitalWrite(PIN_LED_Y, HIGH); delay(300); digitalWrite(PIN_LED_Y, LOW);
  digitalWrite(PIN_LED_R, HIGH); delay(300); digitalWrite(PIN_LED_R, LOW);

  conectarWifi();

  espClient.setInsecure();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setKeepAlive(60);
  mqtt.setBufferSize(512);

  Serial.println("[OK] Setup concluido");
}

void loop() {
  if (!mqtt.connected()) reconnectMQTT();
  mqtt.loop();

  if (millis() - tsUltima < INTERVALO_MS) return;
  tsUltima = millis();

  float temp = 0.0f, umid = 0.0f;
  if (!lerDHT22(temp, umid)) {
    temp = 25.0f;
    umid = 60.0f;
    Serial.println("[DHT22] Fallback: 25C / 60%");
  }
  int fumaca = analogRead(PIN_MQ2);

  const char* nt = nivelTemp(temp);
  const char* nu = nivelUmid(umid);
  const char* nf = nivelFumaca(fumaca);
  int nGeral = max(nivelNum(nt), max(nivelNum(nu), nivelNum(nf)));
  const char* labels[] = {"SEGURO", "ATENCAO", "PERIGO"};

  acionarAtuadores(nGeral);

  Serial.println("\n──────────────────────────────");
  Serial.printf("  Temp  : %.1f C   [%s]\n", temp,   nt);
  Serial.printf("  Umid  : %.1f %%  [%s]\n", umid,   nu);
  Serial.printf("  Fumaca: %d ADC  [%s]\n",  fumaca, nf);
  Serial.printf("  STATUS: %s\n", labels[nGeral]);
  Serial.println("──────────────────────────────");

  publicarStatus(temp, umid, fumaca, labels[nGeral]);
}
