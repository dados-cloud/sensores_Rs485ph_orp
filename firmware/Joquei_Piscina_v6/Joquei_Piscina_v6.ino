/*
KC868-A2 — EINSTEIN JOQUEI — PISCINA (v6)
  =====================================================================
  v2 (27/11): transmissor PH&Temp confirmado na bancada:
    RS485 endereco 1, 9600 baud, funcao 03
    registrador 0 = temperatura da agua x10 (245 = 24,5 C)
    registrador 1 = pH x10 (72 = 7,2)
  A temperatura da agua agora vem do proprio transmissor de pH (DS18B20 nao e usado).
  v3 (27/11): SHT30 do ar na entrada I2C da KC (conector branco de 4 pinos ao lado do RJ45:
    SDA=GPIO4, SCL=GPIO16, 3V3, GND). Enderecos testados: 0x44 e 0x45.
  v4 (27/11): calibracao do pH em 3 pontos (solucoes 4,00 / 6,86 / 9,18) feita na bancada:
    sonda leu 4,7 / 7,4 / 9,3 -> correcao por 2 retas (exata nos 3 pontos).
    Espera 10 s depois da 4G conectar e 10 s entre tentativas de envio.
  >>> Ao recalibrar: troque so os 3 valores PH_LIDO_* na secao CALIBRACAO DO pH.
  >>> ORP (v6): ORP_REAL_PADRAO / ORP_LIDO_PADRAO na secao CALIBRACAO DO ORP.
  v5 (27/11): REGRAS DE ENVIO novas (pedido do Fabio):
    - Normal: a cada 2 horas
    - Saiu da faixa: envia NA HORA (confirmado em 3 leituras seguidas, pra nao alarmar por ruido)
    - Enquanto estiver fora da faixa: envia a cada 15 min
    - Voltou pra faixa: envia NA HORA ("..._normalizou")
    - Temperatura da agua tambem pode ter faixa (desligada ate o Fabio definir)
  v6 (17/12): sonda de ORP (caixa preta, eletrodo de platina) ligada no mesmo RS485:
    endereco mudado de 1 para 2 (registrador 0x0200 = endereco, vale depois de desligar/ligar)
    9600 baud, funcao 03, registrador 0 = ORP em mV x10 (ex.: 2607 = 260,7 mV)
    >>> CONFIRMAR na calibracao (solucao padrao de ORP): reg 0 tem que ler perto do rotulo.
    Registradores 2 a 8 (~224 mV) parecem pontos de calibracao: nao mexer.
    Transmissor branco PH&Temp continua no endereco 1 (sem mudanca).
    Credenciais (MQTT_USER, MQTT_PASS, APN) foram para segredos.h (fora do Git).
    Calibracao do ORP por offset de 1 ponto: secao CALIBRACAO DO ORP.
  Modem: A7670SA. Chip BR Captura/Vivo aceita qualquer APN (testado 27/11).
  =====================================================================
  Le:
    - Sonda de pH          (RS485 Modbus)
    - Sonda de ORP / cloro (RS485 Modbus)
    - SHT30 do ar          (I2C - entrada branca de 4 pinos da KC)
    - Cloro no ar ZE03-CL2 (RS485 Modbus)
    - DS18B20 temperatura da agua (borne TMP1)
  Envia pra TagoIO (device "Joquei - Piscina") pela 4G.

  REGRAS DE ENVIO (v5)
    - Normal: a cada 2 horas
    - Na hora: quando pH, ORP, temp. da agua ou cloro no ar SAEM ou VOLTAM da faixa
    - Enquanto algum estiver fora da faixa: a cada 15 minutos

  >>> Os modelos exatos das sondas ainda nao foram confirmados.
  >>> Enderecos e registradores estao na secao SENSORES RS485,
  >>> marcados com "CONFIRMAR". Ajustar quando o material chegar.

  Bibliotecas: "ModbusMaster" (Doc Walker), "OneWire" (Paul Stoffregen),
               "DallasTemperature" (Miles Burton)
  =====================================================================
*/
#include <ModbusMaster.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <esp_task_wdt.h>

// ===================== TAGOIO / 4G =====================
const char* SERIAL_TAGO = "kc868a2-joquei-piscina";   // Serial do device no TagoIO
#include "segredos.h"   // MQTT_USER, MQTT_PASS, APN (arquivo fora do Git: copie segredos.exemplo.h)
const char* MQTT_HOST   = "tcp://mqtt.tip.us-e1.tago.io:1883";

// ===================== SENSORES (true = instalado) =====================
#define TEM_PH      true    // transmissor PH&Temp (pH + temperatura da agua)
#define TEM_ORP     true    // caixa preta (endereco 2) - 17/12
#define TEM_SHT30   true    // SHT30 na entrada I2C da KC
#define TEM_CLORO   false
#define TEM_DS18B20 false   // nao usado: a temperatura da agua vem do transmissor de pH

// ===================== FAIXAS IDEAIS =====================
const float PH_MIN = 7.2,  PH_MAX = 7.8;
const float ORP_MIN = 650, ORP_MAX = 800;   // mV
const float CLORO_AR_ALERTA = 0.5;          // ppm
// Temperatura da agua: coloque USA_FAIXA_TEMP_AGUA = true e os limites quando o Fabio definir
const bool  USA_FAIXA_TEMP_AGUA = false;
const float TEMP_AGUA_MIN = 28.0, TEMP_AGUA_MAX = 34.0;   // C  <-- CONFIRMAR com o Fabio
const bool  ENVIO_IMEDIATO_FORA_FAIXA = true;
const int   LEITURAS_CONF = 3;              // leituras seguidas pra confirmar que saiu/voltou da faixa (3 x 30 s)

// ===================== CALIBRACAO DO pH (27/11, bancada) =====================
// Valor REAL da solucao  ->  valor que a sonda LEU nela
const float PH_REAL_ACIDO  = 4.00, PH_LIDO_ACIDO  = 4.7;
const float PH_REAL_NEUTRO = 6.86, PH_LIDO_NEUTRO = 7.4;
const float PH_REAL_BASICO = 9.18, PH_LIDO_BASICO = 9.3;

// ===================== CALIBRACAO DO ORP (1 ponto, correcao de offset) =====================
// Valor do ROTULO da solucao padrao de ORP  ->  valor que a sonda LEU nela (mV)
// Deixe os dois iguais (ex.: 0 e 0) para nao corrigir nada.
const float ORP_REAL_PADRAO = 0.0, ORP_LIDO_PADRAO = 0.0;   // <-- preencher na calibracao

const uint32_t INTERVALO_ENVIO   = 2UL * 60UL * 60UL * 1000UL;  // normal: 2 horas
const uint32_t INTERVALO_FORA    = 15UL * 60UL * 1000UL;        // fora da faixa: 15 min
const uint32_t INTERVALO_LEITURA = 30UL * 1000UL;         // le a cada 30 s

// ===================== PINOS KC868-A2 =====================
#define MODEM_BAUD 115200
#define A_RX 13
#define A_TX 5
#define B_RX 34
#define B_TX 13
#define RS485_RX 35
#define RS485_TX 32
#define RS485_BAUD 9600         // todos os sensores RS485 nessa velocidade
#define PINO_DS18B20 33          // borne TMP1
#define I2C_SDA 4                // entrada branca de 4 pinos (SDA)
#define I2C_SCL 16               // entrada branca de 4 pinos (SCL)

// ===================== SENSORES RS485 (CONFIRMAR) =====================
// Cada sensor precisa ter um ENDERECO diferente no mesmo cabo.
// fator = divide o valor bruto (ex.: pH vem 745 -> 7,45 => fator 100)
struct SensorRS485 { const char* nome; uint8_t id; uint16_t reg; float fator; bool comSinal; };
SensorRS485 S_PH    = { "pH",        1, 0x0001,  10.0, false };  // CONFIRMADO 27/11 (72 = 7,2)
SensorRS485 S_TAGUA = { "Temp. agua",1, 0x0000,  10.0, true  };  // CONFIRMADO 27/11 (245 = 24,5 C)
SensorRS485 S_ORP   = { "ORP",       2, 0x0000,  10.0, true  };  // 17/12: end 2, reg 0 = mV x10 (CONFIRMAR na calibracao)
SensorRS485 S_CLORO = { "Cloro ar",  4, 0x0000, 100.0, false };  // <-- CONFIRMAR (ppm)

// ===================== VARIAVEIS =====================
ModbusMaster mb;
OneWire oneWire(PINO_DS18B20);
DallasTemperature ds(&oneWire);

struct Leitura {
  bool okPh=false, okOrp=false, okAr=false, okCloro=false, okAgua=false;
  float ph=0, orp=0, tar=0, uar=0, cloro=0, tagua=0;
} L;
bool primeiraVez=true;

// Alarme com confirmacao: so muda de estado depois de LEITURAS_CONF leituras seguidas
struct Alarme { const char* nome; bool fora; int cont; };
Alarme A_PH    = { "ph",        false, 0 };
Alarme A_ORP   = { "orp",       false, 0 };
Alarme A_TAGUA = { "temp_agua", false, 0 };
Alarme A_CLORO = { "cloro_ar",  false, 0 };
uint32_t ultimoEnvio=0, ultimaLeitura=0;

// =====================================================================
//  MODEM
// =====================================================================
bool comando(const String& cmd, const char* esperado = "OK", unsigned long espera = 3000) {
  if (cmd.length()) { Serial.print(">> "); Serial.println(cmd); }
  while (Serial1.available()) Serial1.read();
  if (cmd.length()) Serial1.println(cmd);
  String resp = "";
  unsigned long ini = millis();
  while (millis() - ini < espera) {
    esp_task_wdt_reset();
    while (Serial1.available()) { char c = Serial1.read(); resp += c; Serial.write(c); }
    if (resp.indexOf(esperado) >= 0) { delay(50); return true; }
    if (resp.indexOf("ERROR") >= 0) return false;
  }
  return false;
}
bool enviaTexto(const String& prefixo, const String& texto, unsigned long espera = 5000) {
  if (!comando(prefixo + String(texto.length()), ">", 3000)) return false;
  Serial1.print(texto);
  return comando("", "OK", espera);
}
bool modemResponde() {
  for (int i = 0; i < 5; i++) if (comando("AT", "OK", 1000)) return true;
  return false;
}
bool iniciaModem() {
  Serial1.begin(MODEM_BAUD, SERIAL_8N1, A_RX, A_TX);
  if (modemResponde()) return true;
  Serial1.end(); delay(200);
  Serial1.begin(MODEM_BAUD, SERIAL_8N1, B_RX, B_TX);
  return modemResponde();
}
bool conectaRede() {
  comando("ATE0");
  if (!comando("AT+CPIN?", "READY")) { Serial.println("!!! Chip nao reconhecido"); return false; }
  comando(String("AT+CGDCONT=1,\"IP\",\"") + APN + "\"");
  for (int i = 0; i < 20; i++) {
    if (comando("AT+CEREG?", ",1", 1500) || comando("AT+CEREG?", ",5", 1500)) break;
    delay(500);
  }
  comando("AT+CGATT=1", "OK", 10000);
  comando("AT+CGACT=1,1", "OK", 15000);
  return comando("AT+CGPADDR=1", "+CGPADDR: 1,", 3000);
}
bool redeOk() { return comando("AT+CGPADDR=1", "+CGPADDR: 1,", 2000); }

void encerraMQTT() {
  comando("AT+CMQTTDISC=0,60", "OK", 3000);
  comando("AT+CMQTTREL=0", "OK", 2000);
  comando("AT+CMQTTSTOP", "OK", 3000);
}
bool enviaTago(const String& payload) {
  if (!redeOk()) { Serial.println("Rede caiu, reconectando..."); conectaRede(); }
  encerraMQTT();
  if (!comando("AT+CMQTTSTART", "+CMQTTSTART: 0", 8000)) { encerraMQTT(); return false; }
  if (!comando(String("AT+CMQTTACCQ=0,\"") + SERIAL_TAGO + "\",0")) { encerraMQTT(); return false; }
  String con = String("AT+CMQTTCONNECT=0,\"") + MQTT_HOST + "\",60,1,\"" + MQTT_USER + "\",\"" + MQTT_PASS + "\"";
  if (!comando(con, "+CMQTTCONNECT: 0,0", 15000)) { Serial.println("!!! MQTT recusou (usuario/senha?)"); encerraMQTT(); return false; }
  String topico = String("$tip/") + SERIAL_TAGO + "/push";
  bool ok = enviaTexto("AT+CMQTTTOPIC=0,", topico) &&
            enviaTexto("AT+CMQTTPAYLOAD=0,", payload) &&
            comando("AT+CMQTTPUB=0,1,60", "+CMQTTPUB: 0,0", 15000);
  encerraMQTT();
  return ok;
}

// =====================================================================
//  SHT30 (I2C) - sem biblioteca extra
// =====================================================================
uint8_t shtEnd = 0;   // 0 = nao achado

uint8_t crcSht(const uint8_t* d) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < 2; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
  }
  return crc;
}
bool achaSht() {
  const uint8_t ends[] = { 0x44, 0x45 };
  for (uint8_t e : ends) {
    Wire.beginTransmission(e);
    if (Wire.endTransmission() == 0) { shtEnd = e; Serial.printf(">>> SHT30 encontrado no endereco 0x%02X\n", e); return true; }
  }
  Serial.println("!!! SHT30 nao encontrado na entrada I2C (confira o encaixe)");
  return false;
}
bool leSht(float& temp, float& umid) {
  if (!shtEnd && !achaSht()) return false;
  Wire.beginTransmission(shtEnd);
  Wire.write(0x24); Wire.write(0x00);            // medicao unica, alta precisao
  if (Wire.endTransmission() != 0) { shtEnd = 0; return false; }
  delay(20);
  if (Wire.requestFrom((int)shtEnd, 6) != 6) { shtEnd = 0; return false; }
  uint8_t d[6];
  for (int i = 0; i < 6; i++) d[i] = Wire.read();
  if (crcSht(d) != d[2] || crcSht(d + 3) != d[5]) { Serial.println("!!! SHT30: leitura com erro (CRC)"); return false; }
  uint16_t rt = (d[0] << 8) | d[1], rh = (d[3] << 8) | d[4];
  temp = -45.0 + 175.0 * rt / 65535.0;
  umid = 100.0 * rh / 65535.0;
  return true;
}

// =====================================================================
//  SENSORES
// =====================================================================
// Calibracao do pH (valores na secao CALIBRACAO DO pH, no topo)
// 2 retas: abaixo do neutro usa acido-neutro, acima usa neutro-basico
float corrigePh(float lido) {
  if (lido <= PH_LIDO_NEUTRO)
    return PH_REAL_ACIDO + (lido - PH_LIDO_ACIDO) * (PH_REAL_NEUTRO - PH_REAL_ACIDO) / (PH_LIDO_NEUTRO - PH_LIDO_ACIDO);
  return PH_REAL_NEUTRO + (lido - PH_LIDO_NEUTRO) * (PH_REAL_BASICO - PH_REAL_NEUTRO) / (PH_LIDO_BASICO - PH_LIDO_NEUTRO);
}

bool leRS485(SensorRS485& s, float& valor) {
  esp_task_wdt_reset();
  mb.begin(s.id, Serial2);
  for (int t = 0; t < 2; t++) {
    if (mb.readHoldingRegisters(s.reg, 1) == mb.ku8MBSuccess) {
      uint16_t b = mb.getResponseBuffer(0);
      valor = (s.comSinal ? (float)(int16_t)b : (float)b) / s.fator;
      return true;
    }
    delay(100);
  }
  Serial.printf("!!! %s nao respondeu (endereco %d)\n", s.nome, s.id);
  return false;
}
void leTudo() {
  float v;
  if (TEM_PH)    { L.okPh    = leRS485(S_PH, v);
                   // 14,0 = sonda de pH desconectada (transmissor trava no maximo)
                   if (L.okPh && v >= 13.95) { L.okPh = false; Serial.println("!!! Sonda de pH desconectada (14,0)"); }
                   if (L.okPh) { L.ph = corrigePh(v); Serial.printf("[pH] lido=%.1f corrigido=%.2f\n", v, L.ph); } } delay(50);
  if (TEM_PH)    { bool t = leRS485(S_TAGUA, v);
                   // 80,0 C = sensor de temperatura desconectado (transmissor trava no maximo)
                   L.okAgua = t && v > -20 && v < 79.9; if (L.okAgua) L.tagua = v;
                   else if (t) Serial.println("!!! Sensor de temperatura da agua desconectado (80,0 C)"); } delay(50);
  if (TEM_ORP)   { L.okOrp   = leRS485(S_ORP, v);   if (L.okOrp) { L.orp = v + (ORP_REAL_PADRAO - ORP_LIDO_PADRAO); Serial.printf("[ORP] lido=%.1f corrigido=%.1f mV\n", v, L.orp); } }   delay(50);
  if (TEM_SHT30) { float t, u; L.okAr = leSht(t, u); if (L.okAr) { L.tar = t; L.uar = u; } }
  if (TEM_CLORO) { L.okCloro = leRS485(S_CLORO, v); if (L.okCloro) L.cloro = v; }
  if (TEM_DS18B20) {
    ds.requestTemperatures();
    float t = ds.getTempCByIndex(0);
    L.okAgua = (t != DEVICE_DISCONNECTED_C && t > -20 && t < 80);
    if (L.okAgua) L.tagua = t; else Serial.println("!!! DS18B20 nao respondeu");
  }
  Serial.printf("[leitura] pH=%.2f ORP=%.0fmV agua=%.1fC | ar=%.1fC %.0f%% | cloro=%.2fppm\n",
                L.ph, L.orp, L.tagua, L.tar, L.uar, L.cloro);
}

// =====================================================================
//  MONTA E ENVIA
// =====================================================================
String montaPayload(const char* motivo) {
  String p = "[";
  auto add = [&](const String& s) { if (p.length() > 1) p += ";"; p += s; };
  if (L.okPh)    add("ph:=" + String(L.ph, 2));
  if (L.okOrp)   add("orp:=" + String(L.orp, 0));
  if (L.okAgua)  add("temp_agua:=" + String(L.tagua, 1));
  if (L.okAr)  { add("temp_ar:=" + String(L.tar, 1)); add("umid_ar:=" + String(L.uar, 0)); }
  if (L.okCloro) add("cloro_ar:=" + String(L.cloro, 2));
  add(String("motivo=") + motivo);
  p += "]";
  return p;
}
void envia(const char* motivo) {
  String payload = montaPayload(motivo);
  Serial.println("\n----- ENVIANDO (" + String(motivo) + "): " + payload);
  for (int t = 1; t <= 3; t++) {
    if (enviaTago(payload)) { Serial.println(">>> ENVIADO COM SUCESSO"); ultimoEnvio = millis(); return; }
    Serial.printf("!!! Falha no envio (tentativa %d de 3)\n", t);
    for (int i = 0; i < 10; i++) { delay(1000); esp_task_wdt_reset(); }
  }
  ultimoEnvio = millis();
}

// =====================================================================
//  SETUP / LOOP
// =====================================================================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n===== KC868-A2 JOQUEI - PISCINA (v6) =====");

  esp_task_wdt_config_t wdt = { .timeout_ms = 180000, .idle_core_mask = 0, .trigger_panic = true };
  esp_task_wdt_reconfigure(&wdt);
  esp_task_wdt_add(NULL);

  Serial2.begin(RS485_BAUD, SERIAL_8N1, RS485_RX, RS485_TX);
  if (TEM_SHT30) { Wire.begin(I2C_SDA, I2C_SCL); achaSht(); }
  if (TEM_DS18B20) ds.begin();

  Serial.println("Esperando o modem ligar (10 s)...");
  for (int i = 0; i < 10; i++) { delay(1000); esp_task_wdt_reset(); }
  if (!iniciaModem()) Serial.println("!!! Modem nao respondeu");
  else if (conectaRede()) {
    Serial.println(">>> 4G conectada (esperando 10 s a rede estabilizar)");
    for (int i = 0; i < 10; i++) { delay(1000); esp_task_wdt_reset(); }
  }
  else Serial.println("!!! Problema na 4G (vai tentar de novo no envio)");
}

// Devolve true quando o estado do alarme MUDOU (ja confirmado)
bool atualiza(Alarme& a, bool valido, bool foraAgora) {
  if (!valido) { a.cont = 0; return false; }          // sensor sem leitura: nao mexe no alarme
  if (foraAgora == a.fora) { a.cont = 0; return false; }
  if (++a.cont < LEITURAS_CONF) {
    Serial.printf("[alarme] %s %s? confirmando (%d/%d)\n", a.nome, foraAgora ? "fora da faixa" : "normalizou", a.cont, LEITURAS_CONF);
    return false;
  }
  a.fora = foraAgora; a.cont = 0;
  return true;
}
bool algumFora() { return A_PH.fora || A_ORP.fora || A_TAGUA.fora || A_CLORO.fora; }

void loop() {
  esp_task_wdt_reset();
  if (millis() - ultimaLeitura < INTERVALO_LEITURA && !primeiraVez) { delay(200); return; }
  ultimaLeitura = millis();
  leTudo();

  bool fPh    = L.okPh    && (L.ph < PH_MIN || L.ph > PH_MAX);
  bool fOrp   = L.okOrp   && (L.orp < ORP_MIN || L.orp > ORP_MAX);
  bool fTagua = USA_FAIXA_TEMP_AGUA && L.okAgua && (L.tagua < TEMP_AGUA_MIN || L.tagua > TEMP_AGUA_MAX);
  bool fCloro = L.okCloro && (L.cloro >= CLORO_AR_ALERTA);

  if (primeiraVez) {
    A_PH.fora = fPh; A_ORP.fora = fOrp; A_TAGUA.fora = fTagua; A_CLORO.fora = fCloro;
    primeiraVez = false;
    envia(algumFora() ? "inicio_fora_da_faixa" : "inicio");
    return;
  }
  if (ENVIO_IMEDIATO_FORA_FAIXA) {
    if (atualiza(A_PH,    L.okPh,    fPh))    { envia(A_PH.fora    ? "ph_fora_da_faixa"        : "ph_normalizou");        return; }
    if (atualiza(A_ORP,   L.okOrp,   fOrp))   { envia(A_ORP.fora   ? "orp_fora_da_faixa"       : "orp_normalizou");       return; }
    if (atualiza(A_TAGUA, USA_FAIXA_TEMP_AGUA && L.okAgua, fTagua))
                                             { envia(A_TAGUA.fora ? "temp_agua_fora_da_faixa" : "temp_agua_normalizou"); return; }
    if (atualiza(A_CLORO, L.okCloro, fCloro)) { envia(A_CLORO.fora ? "cloro_ar_alto"           : "cloro_ar_normalizou");  return; }
  }
  uint32_t intervalo = algumFora() ? INTERVALO_FORA : INTERVALO_ENVIO;
  if (millis() - ultimoEnvio >= intervalo) envia(algumFora() ? "periodico_fora_da_faixa" : "periodico");
}