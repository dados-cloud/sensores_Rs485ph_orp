/*
  KC868-A2 — EINSTEIN JOQUEI — PISCINA — TESTE PELO WI-FI (17/12)
  =====================================================================
  Versao de BANCADA do v6: em vez do modem 4G, manda pelo Wi-Fi do ESP32.
  Mesmo TagoIO, mesmo device, mesmo formato de dados (TagoTIP por MQTT).
  NAO e o firmware de producao: na piscina vai o Joquei_Piscina_v6 (4G).

  Le:
    - Transmissor branco PH&Temp  (RS485 endereco 1: reg 0 = temp x10, reg 1 = pH x10)
    - Caixa preta ORP             (RS485 endereco 2: reg 0 = mV x10, com sinal)
    - SHT30 do ar                 (I2C, entrada branca: SDA 4 / SCL 16)
  Envia a cada 1 minuto (teste).

  Sem biblioteca extra: Modbus feito no codigo e MQTT do proprio ESP32 (mqtt_client.h).
  Serial Monitor: 115200.
  =====================================================================
*/
#include <WiFi.h>
#include <Wire.h>
#include "mqtt_client.h"

// ===================== CONFIGURACAO =====================
#include "segredos.h"   // WIFI_SSID, WIFI_SENHA, MQTT_USER, MQTT_PASS (fora do Git: copie segredos.exemplo.h)
const char* SERIAL_TAGO = "kc868a2-teste-bancada";      // device de TESTE criado no TagoIO (mesmo Serial)
const char* MQTT_URI    = "mqtt://mqtt.tip.us-e1.tago.io:1883";

// ===================== CALIBRACAO (mesma do v6) =====================
const float PH_REAL_ACIDO  = 4.00, PH_LIDO_ACIDO  = 4.7;
const float PH_REAL_NEUTRO = 6.86, PH_LIDO_NEUTRO = 7.4;
const float PH_REAL_BASICO = 9.18, PH_LIDO_BASICO = 9.3;
const float ORP_REAL_PADRAO = 0.0, ORP_LIDO_PADRAO = 0.0;

const uint32_t INTERVALO_ENVIO = 60UL * 1000UL;   // teste: 1 minuto

// ===================== PINOS KC868-A2 =====================
#define RS485_RX 35
#define RS485_TX 32
#define I2C_SDA 4
#define I2C_SCL 16
HardwareSerial rs485(2);

// =====================================================================
//  MODBUS RTU (sem biblioteca)
// =====================================================================
uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) { c ^= d[i]; for (int b = 0; b < 8; b++) c = (c & 1) ? (c >> 1) ^ 0xA001 : (c >> 1); }
  return c;
}
bool leReg(uint8_t id, uint16_t reg, uint16_t &v) {
  for (int t = 0; t < 3; t++) {
    uint8_t q[8] = { id, 3, (uint8_t)(reg >> 8), (uint8_t)reg, 0, 1, 0, 0 };
    uint16_t c = crc16(q, 6); q[6] = c & 0xFF; q[7] = c >> 8;
    while (rs485.available()) rs485.read();
    rs485.write(q, 8); rs485.flush();
    uint8_t r[16]; int n = 0; unsigned long ini = millis(), ult = 0;
    while (millis() - ini < 300) {
      if (rs485.available() && n < 16) { r[n++] = rs485.read(); ult = millis(); }
      if (n > 0 && millis() - ult > 20) break;
    }
    if (n == 7 && r[0] == id && r[1] == 3) {
      uint16_t cc = crc16(r, 5);
      if (r[5] == (cc & 0xFF) && r[6] == (cc >> 8)) { v = (r[3] << 8) | r[4]; return true; }
    }
    delay(100);
  }
  return false;
}

// =====================================================================
//  SHT30 (I2C)
// =====================================================================
uint8_t shtEnd = 0;
uint8_t crcSht(const uint8_t* d) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < 2; i++) { crc ^= d[i]; for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1); }
  return crc;
}
bool achaSht() {
  const uint8_t ends[] = { 0x44, 0x45 };
  for (uint8_t e : ends) { Wire.beginTransmission(e); if (Wire.endTransmission() == 0) { shtEnd = e; return true; } }
  return false;
}
bool leSht(float& t, float& u) {
  if (!shtEnd && !achaSht()) return false;
  Wire.beginTransmission(shtEnd); Wire.write(0x24); Wire.write(0x00);
  if (Wire.endTransmission() != 0) { shtEnd = 0; return false; }
  delay(20);
  if (Wire.requestFrom((int)shtEnd, 6) != 6) { shtEnd = 0; return false; }
  uint8_t d[6]; for (int i = 0; i < 6; i++) d[i] = Wire.read();
  if (crcSht(d) != d[2] || crcSht(d + 3) != d[5]) return false;
  t = -45.0 + 175.0 * ((d[0] << 8) | d[1]) / 65535.0;
  u = 100.0 * ((d[3] << 8) | d[4]) / 65535.0;
  return true;
}

float corrigePh(float lido) {
  if (lido <= PH_LIDO_NEUTRO)
    return PH_REAL_ACIDO + (lido - PH_LIDO_ACIDO) * (PH_REAL_NEUTRO - PH_REAL_ACIDO) / (PH_LIDO_NEUTRO - PH_LIDO_ACIDO);
  return PH_REAL_NEUTRO + (lido - PH_LIDO_NEUTRO) * (PH_REAL_BASICO - PH_REAL_NEUTRO) / (PH_LIDO_BASICO - PH_LIDO_NEUTRO);
}

// =====================================================================
//  WI-FI + MQTT (cliente MQTT do proprio ESP32)
// =====================================================================
esp_mqtt_client_handle_t cli = nullptr;
volatile bool mqttOk = false;

static void eventoMqtt(void*, esp_event_base_t, int32_t id, void* dados) {
  esp_mqtt_event_handle_t ev = (esp_mqtt_event_handle_t)dados;
  switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED: {
      mqttOk = true; Serial.println(">>> MQTT conectado no TagoIO");
      String ack = String("$tip/") + SERIAL_TAGO + "/ack";      // resposta do TagoIO (OK|n ou ERR|...)
      esp_mqtt_client_subscribe(cli, ack.c_str(), 1);
      break;
    }
    case MQTT_EVENT_DATA:
      Serial.printf("<<< TagoIO respondeu: %.*s\n", ev->data_len, ev->data);   // OK|5 = 5 dados gravados
      break;
    case MQTT_EVENT_DISCONNECTED: mqttOk = false; Serial.println("!!! MQTT desconectado (tentando de novo...)"); break;
    case MQTT_EVENT_PUBLISHED:    Serial.printf(">>> ENVIADO COM SUCESSO (msg %d confirmada)\n", ev->msg_id); break;
    case MQTT_EVENT_ERROR:        Serial.println("!!! Erro MQTT: confira MQTT_USER / MQTT_PASS e a internet do Wi-Fi"); break;
    default: break;
  }
}

void conectaWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Conectando no Wi-Fi \"%s\"", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print("."); }
  if (WiFi.status() == WL_CONNECTED) Serial.printf("\n>>> Wi-Fi conectado (sinal %d dBm)\n", WiFi.RSSI());
  else Serial.println("\n!!! Wi-Fi nao conectou (nome/senha? rede 2,4 GHz?)");
}

void iniciaMqtt() {
  esp_mqtt_client_config_t cfg = {};
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  cfg.broker.address.uri = MQTT_URI;
  cfg.credentials.username = MQTT_USER;
  cfg.credentials.client_id = SERIAL_TAGO;
  cfg.credentials.authentication.password = MQTT_PASS;
#else
  cfg.uri = MQTT_URI;
  cfg.username = MQTT_USER;
  cfg.client_id = SERIAL_TAGO;
  cfg.password = MQTT_PASS;
#endif
  cli = esp_mqtt_client_init(&cfg);
  esp_mqtt_client_register_event(cli, (esp_mqtt_event_id_t)ESP_EVENT_ANY_ID, eventoMqtt, nullptr);
  esp_mqtt_client_start(cli);
}

// =====================================================================
//  LEITURA E ENVIO
// =====================================================================
String leTudo() {
  String p = "[";
  auto add = [&](const String& s) { if (p.length() > 1) p += ";"; p += s; };
  uint16_t v;

  if (leReg(1, 1, v)) {
    float lido = v / 10.0;
    if (lido < 13.95) { float ph = corrigePh(lido); add("ph:=" + String(ph, 2)); Serial.printf("[pH] lido=%.1f corrigido=%.2f\n", lido, ph); }
    else Serial.println("!!! Sonda de pH desconectada (14,0)");
  } else Serial.println("!!! pH nao respondeu (endereco 1)");
  delay(50);

  if (leReg(1, 0, v)) {
    float t = v / 10.0;
    if (t > -20 && t < 79.9) { add("temp_agua:=" + String(t, 1)); Serial.printf("[agua] %.1f C\n", t); }
    else Serial.println("!!! Sensor de temperatura da agua desconectado (80,0 C)");
  } else Serial.println("!!! Temp. agua nao respondeu (endereco 1)");
  delay(50);

  if (leReg(2, 0, v)) {
    float lido = (int16_t)v / 10.0;
    float orp = lido + (ORP_REAL_PADRAO - ORP_LIDO_PADRAO);
    add("orp:=" + String(orp, 0)); Serial.printf("[ORP] lido=%.1f corrigido=%.1f mV\n", lido, orp);
  } else Serial.println("!!! ORP nao respondeu (endereco 2)");

  float t, u;
  if (leSht(t, u)) { add("temp_ar:=" + String(t, 1)); add("umid_ar:=" + String(u, 0)); Serial.printf("[ar] %.1f C %.0f%%\n", t, u); }
  else Serial.println("!!! SHT30 nao respondeu");

  add("motivo=teste_wifi");
  p += "]";
  return p;
}

uint32_t ultimoEnvio = 0;
bool primeira = true;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n===== KC868-A2 JOQUEI - PISCINA - TESTE WI-FI =====");
  rs485.begin(9600, SERIAL_8N1, RS485_RX, RS485_TX);
  Wire.begin(I2C_SDA, I2C_SCL);
  if (achaSht()) Serial.printf(">>> SHT30 no endereco 0x%02X\n", shtEnd);
  conectaWifi();
  iniciaMqtt();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) { conectaWifi(); delay(2000); return; }
  if (!primeira && millis() - ultimoEnvio < INTERVALO_ENVIO) { delay(200); return; }
  if (!mqttOk) { static uint32_t aviso = 0; if (millis() - aviso > 5000) { Serial.println("Esperando o MQTT conectar..."); aviso = millis(); } delay(200); return; }

  primeira = false;
  ultimoEnvio = millis();
  String payload = leTudo();
  String topico = String("$tip/") + SERIAL_TAGO + "/push";
  Serial.println("----- ENVIANDO: " + payload);
  int id = esp_mqtt_client_publish(cli, topico.c_str(), payload.c_str(), 0, 1, 0);
  if (id < 0) Serial.println("!!! Falha ao publicar");
}
