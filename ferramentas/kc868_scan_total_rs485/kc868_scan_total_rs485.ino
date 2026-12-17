/*
 * KC868-A2 -> varredura TOTAL do RS-485 (Modbus RTU), sem biblioteca
 *
 * Fase 1 (rapida): combinacoes mais comuns (9600/4800, 8N1, enderecos 1-10).
 * Fase 2 (total):  velocidades 1200 a 115200, paridades 8N1/8E1/8O1,
 *                  enderecos 1 a 255, funcoes 03 e 04.
 * Lista TODOS os sensores que responderem na mesma velocidade e le todos a cada 2 s.
 *
 * RS-485 do KC868-A2: RXD = GPIO35, TXD = GPIO32.
 * Serial Monitor: 115200 baud.
 * Teste com o eletrodo em agua de torneira (pH ~7): um registrador perto de
 * 700 provavelmente e pH x 100; perto de 250 provavelmente e 25,0 C.
 */
#include <HardwareSerial.h>

#define RS485_RX 35
#define RS485_TX 32
HardwareSerial rs485(2);

const uint8_t N_REGS = 8;   // le os registradores 0 a 7

uint32_t okBaud = 0; uint32_t okCfg = 0;
uint8_t okIds[16], okFuncs[16]; int nOk = 0;   // todos os sensores achados
uint32_t timeoutMs = 300;

uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) { c ^= d[i]; for (int b = 0; b < 8; b++) c = (c & 1) ? (c >> 1) ^ 0xA001 : (c >> 1); }
  return c;
}

int pedir(uint8_t id, uint8_t func, uint16_t reg, uint16_t qtd, uint8_t *r, int maxLen) {
  uint8_t q[8] = {id, func, (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(qtd >> 8), (uint8_t)qtd, 0, 0};
  uint16_t c = crc16(q, 6); q[6] = c & 0xFF; q[7] = c >> 8;
  while (rs485.available()) rs485.read();
  rs485.write(q, 8); rs485.flush();
  int n = 0; unsigned long ini = millis(), ult = 0;
  while (millis() - ini < timeoutMs) {
    if (rs485.available() && n < maxLen) { r[n++] = rs485.read(); ult = millis(); }
    if (n > 0 && millis() - ult > 30) break;
  }
  return n;
}

bool valida(const uint8_t *r, int n, uint8_t id, uint8_t func) {
  if (n < 5 || r[0] != id || r[1] != func) return false;
  uint16_t c = crc16(r, n - 2);
  return r[n - 2] == (c & 0xFF) && r[n - 1] == (c >> 8);
}

void mostrar(const uint8_t *r, int n) {
  for (int i = 0; i + 1 < r[2] && 4 + i < n; i += 2) {
    uint16_t v = (r[3 + i] << 8) | r[4 + i];
    Serial.printf("   reg %d = %5u  (0x%04X)  /10=%.1f  /100=%.2f\n", i / 2, v, v, v / 10.0, v / 100.0);
  }
}

const char *nomeCfg(uint32_t cfg) { return cfg == SERIAL_8E1 ? "8E1" : cfg == SERIAL_8O1 ? "8O1" : "8N1"; }

// Testa uma faixa; devolve true se achou
bool varrer(const uint32_t *bauds, int nb, const uint32_t *cfgs, int nc, uint8_t idIni, uint8_t idFim) {
  uint8_t r[64];
  for (int b = 0; b < nb; b++) {
    for (int c = 0; c < nc; c++) {
      rs485.end(); rs485.begin(bauds[b], cfgs[c], RS485_RX, RS485_TX); delay(50);
      timeoutMs = 60 + (uint32_t)(25UL * 11UL * 1000UL / bauds[b]);   // ~25 bytes de resposta
      Serial.printf("Testando %lu baud %s, enderecos %u-%u...\n", (unsigned long)bauds[b], nomeCfg(cfgs[c]), idIni, idFim);
      for (uint16_t id = idIni; id <= idFim; id++) {
        for (uint8_t func : {3, 4}) {
          int n = pedir((uint8_t)id, func, 0, N_REGS, r, sizeof(r));
          if (valida(r, n, (uint8_t)id, func)) {
            Serial.printf("\n*** ACHEI: %lu baud | %s | endereco %u | funcao %02u ***\n",
                          (unsigned long)bauds[b], nomeCfg(cfgs[c]), (unsigned)id, func);
            mostrar(r, n);
            okBaud = bauds[b]; okCfg = cfgs[c];
            if (nOk < 16) { okIds[nOk] = (uint8_t)id; okFuncs[nOk] = func; nOk++; }
            break;   // proximo endereco (nao repete a funcao 04 se a 03 respondeu)
          } else if (n > 0) {
            Serial.printf("   (algo chegou no endereco %u com %d bytes, mas invalido: confira A/B e paridade)\n", (unsigned)id, n);
          }
        }
      }
      if (nOk > 0) {   // terminou esta velocidade/paridade com sensores achados
        Serial.printf("\nTotal de sensores achados: %d\n", nOk);
        return true;
      }
    }
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Varredura RS-485 / Modbus RTU ===");

  const uint32_t baudsRapido[] = {9600, 4800};
  const uint32_t cfgRapido[]   = {SERIAL_8N1};
  bool achou = varrer(baudsRapido, 2, cfgRapido, 1, 1, 10);

  if (!achou) {
    Serial.println("\nFase rapida sem resposta. Comecando a varredura total (10-15 min)...");
    const uint32_t baudsTotal[] = {9600, 4800, 19200, 2400, 38400, 1200, 57600, 115200};
    const uint32_t cfgTotal[]   = {SERIAL_8N1, SERIAL_8E1, SERIAL_8O1};
    achou = varrer(baudsTotal, 8, cfgTotal, 3, 1, 255);
  }

  if (!achou) {
    Serial.println("\nNada respondeu. Confira: transmissor com 12 V (+ e -), A no A+, B no B-, GND comum.");
    Serial.println("Depois inverta os dois fios verdes (A <-> B) e rode de novo.");
  } else {
    rs485.end(); rs485.begin(okBaud, okCfg, RS485_RX, RS485_TX);
    timeoutMs = 300;
    Serial.println("\nLendo a cada 2 s. Mude o eletrodo de agua (ou aqueca a sonda) e veja qual reg muda:");
  }
}

void loop() {
  if (!nOk) return;
  uint8_t r[64];
  for (int k = 0; k < nOk; k++) {
    int n = pedir(okIds[k], okFuncs[k], 0, N_REGS, r, sizeof(r));
    Serial.printf("-- sensor no endereco %u\n", okIds[k]);
    if (valida(r, n, okIds[k], okFuncs[k])) mostrar(r, n); else Serial.println("   sem resposta");
    delay(100);
  }
  delay(2000);
}
