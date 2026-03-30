// codigo foi comentado e refatorado por AI para garantir funcionamente com a conexão (erro persistente encontrado)

#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>

// ====================== CONFIG ======================
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// Terá que trocar o ip para rodar. Substitua pelo Ipv4 da sua própria maquina
const char* BACKEND_URL = "http://192.168.15.100:8080/telemetria";

const char* DEVICE_ID = "pico-w-sim-001";

constexpr uint8_t PIN_SENSOR_DIGITAL = 15;
constexpr uint8_t PIN_SENSOR_ANALOGICO = 26; 

constexpr unsigned long WIFI_RETRY_MS = 10000;
constexpr unsigned long DEBOUNCE_MS = 50;
constexpr unsigned long ANALOG_SAMPLE_MS = 200;
constexpr unsigned long ANALOG_SEND_MS = 5000;
constexpr unsigned long QUEUE_PROCESS_MS = 1000;

constexpr int ANALOG_WINDOW = 10;
constexpr uint8_t MAX_QUEUE = 20;
constexpr uint8_t MAX_RETRIES = 5;
constexpr unsigned long RETRY_BASE_MS = 2000;
constexpr unsigned long EPOCH_BASE = 1767225600UL;

struct TelemetryMsg {
  char instante[25];       // "YYYY-MM-DDTHH:MM:SSZ"
  char tipoSensor[20];     // o nosso vai só falar "potenciometro"
  char natureza[12];       // "analogico" | "discreto"
  char valor[16];          // valor como texto (backend espera string)
  uint8_t tentativas;
  unsigned long proximaTentativaMs;
};

TelemetryMsg fila[MAX_QUEUE];
uint8_t qHead = 0;
uint8_t qTail = 0;
uint8_t qCount = 0;

// ====================== DIGITAL (IRQ + debounce) ======================
volatile bool irqMudou = false;
volatile unsigned long irqMs = 0;
int estadoDigitalEstavel = HIGH;

// ====================== ANALOGICO (media movel) ======================
uint16_t analogSamples[ANALOG_WINDOW];
uint32_t analogSum = 0;
uint8_t analogIndex = 0;

// ====================== TIMERS ======================
unsigned long lastWifiTryMs = 0;
unsigned long lastAnalogSampleMs = 0;
unsigned long lastAnalogSendMs = 0;
unsigned long lastQueueProcessMs = 0;

// ====================================================

void onDigitalChangeISR() {
  irqMudou = true;
  irqMs = millis();
}

void buildRFC3339(char* out, size_t len) {
  time_t nowEpoch = (time_t)(EPOCH_BASE + millis() / 1000UL);
  struct tm* t = gmtime(&nowEpoch);
  if (!t) {
    snprintf(out, len, "2026-01-01T00:00:00Z");
    return;
  }

  snprintf(
    out, len,
    "%04d-%02d-%02dT%02d:%02d:%02dZ",
    t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
    t->tm_hour, t->tm_min, t->tm_sec
  );
}

bool enqueueTelemetry(const char* tipo, const char* natureza, const char* valor) {
  if (qCount >= MAX_QUEUE) {
    Serial.println("[FILA] cheia, descartando telemetria");
    return false;
  }

  TelemetryMsg msg;
  buildRFC3339(msg.instante, sizeof(msg.instante));
  snprintf(msg.tipoSensor, sizeof(msg.tipoSensor), "%s", tipo);
  snprintf(msg.natureza, sizeof(msg.natureza), "%s", natureza);
  snprintf(msg.valor, sizeof(msg.valor), "%s", valor);
  msg.tentativas = 0;
  msg.proximaTentativaMs = 0;

  fila[qTail] = msg;
  qTail = (qTail + 1) % MAX_QUEUE;
  qCount++;

  Serial.printf("[FILA] enfileirada (%s/%s=%s). pendentes=%u\n",
                msg.tipoSensor, msg.natureza, msg.valor, qCount);
  return true;
}

void popQueue() {
  if (qCount == 0) return;
  qHead = (qHead + 1) % MAX_QUEUE;
  qCount--;
}

String buildPayload(const TelemetryMsg& msg) {
  String payload = "{";
  payload += "\"id_dispositivo\":\"" + String(DEVICE_ID) + "\",";
  payload += "\"instante\":\"" + String(msg.instante) + "\",";
  payload += "\"tipo_sensor\":\"" + String(msg.tipoSensor) + "\",";
  payload += "\"natureza_leitura\":\"" + String(msg.natureza) + "\",";
  payload += "\"valor_coletado\":\"" + String(msg.valor) + "\"";
  payload += "}";
  return payload;
}

bool postTelemetry(const TelemetryMsg& msg) {
  HTTPClient http;
  http.begin(BACKEND_URL);
  http.addHeader("Content-Type", "application/json");

  String payload = buildPayload(msg);
  int status = http.POST(payload);
  String response = http.getString();
  http.end();

  Serial.printf("[HTTP] status=%d resp=%s\n", status, response.c_str());

  // O status que meu back vai dar se tiver ok
   return (status == 200 || status == 202);
}

void ensureWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  unsigned long now = millis();
  if (now - lastWifiTryMs < WIFI_RETRY_MS) return;
  lastWifiTryMs = now;

  Serial.printf("[WIFI] reconectando ao SSID '%s'...\n", WIFI_SSID);
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void processQueue() {
  if (qCount == 0) return;
  if (WiFi.status() != WL_CONNECTED) return;

  TelemetryMsg& msg = fila[qHead];
  unsigned long now = millis();

  if (now < msg.proximaTentativaMs) return;

  bool ok = postTelemetry(msg);
  if (ok) {
    Serial.println("[FILA] envio OK, removendo da fila");
    popQueue();
    return;
  }

  msg.tentativas++;
  if (msg.tentativas > MAX_RETRIES) {
    Serial.println("[FILA] max retries atingido, descartando mensagem");
    popQueue();
    return;
  }

  unsigned long backoff = RETRY_BASE_MS * (1UL << min((int)msg.tentativas, 4));
  msg.proximaTentativaMs = now + backoff;
  Serial.printf("[FILA] falha envio, retry %u em %lu ms\n", msg.tentativas, backoff);
}

void sampleAnalog() {
  uint16_t raw = analogRead(PIN_SENSOR_ANALOGICO);

  analogSum -= analogSamples[analogIndex];
  analogSamples[analogIndex] = raw;
  analogSum += raw;
  analogIndex = (analogIndex + 1) % ANALOG_WINDOW;
}

float getAnalogAvgVoltage() {
  float avgRaw = (float)analogSum / (float)ANALOG_WINDOW;
  return (avgRaw / 4095.0f) * 3.3f;
}

void handleDigitalDebounced() {
  bool localIrq;
  unsigned long localIrqMs;

  noInterrupts();
  localIrq = irqMudou;
  localIrqMs = irqMs;
  interrupts();

  if (!localIrq) return;
  if (millis() - localIrqMs < DEBOUNCE_MS) return;

  int leitura = digitalRead(PIN_SENSOR_DIGITAL);

  if (leitura != estadoDigitalEstavel) {
    estadoDigitalEstavel = leitura;
    const char* valor = (estadoDigitalEstavel == LOW) ? "1" : "0"; // botão pressionado = LOW
    enqueueTelemetry("presenca_simulada", "discreto", valor);

    Serial.printf("[DIGITAL] estado estavel mudou para %s\n", valor);
  }

  noInterrupts();
  irqMudou = false;
  interrupts();
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(PIN_SENSOR_DIGITAL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_SENSOR_DIGITAL), onDigitalChangeISR, CHANGE);
  estadoDigitalEstavel = digitalRead(PIN_SENSOR_DIGITAL);

  analogReadResolution(12);
  for (int i = 0; i < ANALOG_WINDOW; i++) {
    analogSamples[i] = analogRead(PIN_SENSOR_ANALOGICO);
    analogSum += analogSamples[i];
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.println("=== Pico W Telemetria iniciado ===");
  Serial.printf("Backend: %s\n", BACKEND_URL);
}

void loop() {
  unsigned long now = millis();

  ensureWiFi();
  handleDigitalDebounced();

  if (now - lastAnalogSampleMs >= ANALOG_SAMPLE_MS) {
    lastAnalogSampleMs = now;
    sampleAnalog();
  }

  if (now - lastAnalogSendMs >= ANALOG_SEND_MS) {
    lastAnalogSendMs = now;

    float v = getAnalogAvgVoltage();
    char valor[16];
    snprintf(valor, sizeof(valor), "%.3f", v);

    enqueueTelemetry("potenciometro", "analogico", valor);
    Serial.printf("[ANALOG] media=%.3f V\n", v);
  }

  if (now - lastQueueProcessMs >= QUEUE_PROCESS_MS) {
    lastQueueProcessMs = now;
    processQueue();
  }
}