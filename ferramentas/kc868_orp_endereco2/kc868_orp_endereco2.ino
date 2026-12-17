/*
 * KC868-A2 -> muda o endereco da caixa preta (ORP) de 1 para 2  (v3)
 *
 * O registrador 0x0200 vale 1 e aceita escrita: provavel registrador do endereco,
 * mas o aparelho so troca depois de DESLIGAR E LIGAR.
 *
 * LIGAR SO A CAIXA PRETA NO A+/B-.
 * Rodada 1: escreve 2 em 0x0200 e pede pra desligar/ligar a fonte.
 * Rodada 2 (depois de religar a fonte de 12 V): confere.
 *   - respondeu no 2 -> PRONTO
 *   - continua no 1  -> avisa (nao mexe em nada)
 *
 * Serial Monitor: 115200.  9600 8N1.  RS-485: RX 35 / TX 32.
 */
#include <HardwareSerial.h>

#define RS485_RX 35
#define RS485_TX 32
HardwareSerial rs485(2);

const uint16_t REG_END = 0x0200;

uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) { c ^= d[i]; for (int b = 0; b < 8; b++) c = (c & 1) ? (c >> 1) ^ 0xA001 : (c >> 1); }
  return c;
}
int troca(const uint8_t *q, uint8_t *r, int maxLen) {
  while (rs485.available()) rs485.read();
  rs485.write(q, 8); rs485.flush();
  int n = 0; unsigned long ini = millis(), ult = 0;
  while (millis() - ini < 300) {
    if (rs485.available() && n < maxLen) { r[n++] = rs485.read(); ult = millis(); }
    if (n > 0 && millis() - ult > 20) break;
  }
  return n;
}
bool crcOk(const uint8_t *r, int n) {
  if (n < 5) return false;
  uint16_t c = crc16(r, n - 2);
  return r[n - 2] == (c & 0xFF) && r[n - 1] == (c >> 8);
}
bool le(uint8_t id, uint16_t reg, uint16_t &v) {
  for (int t = 0; t < 3; t++) {
    uint8_t q[8] = { id, 3, (uint8_t)(reg >> 8), (uint8_t)reg, 0, 1, 0, 0 };
    uint16_t c = crc16(q, 6); q[6] = c & 0xFF; q[7] = c >> 8;
    uint8_t r[16]; int n = troca(q, r, sizeof(r));
    if (n == 7 && crcOk(r, n) && r[0] == id && r[1] == 3) { v = (r[3] << 8) | r[4]; return true; }
    delay(100);
  }
  return false;
}
bool escreve(uint8_t id, uint16_t reg, uint16_t v) {
  uint8_t q[8] = { id, 6, (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(v >> 8), (uint8_t)v, 0, 0 };
  uint16_t c = crc16(q, 6); q[6] = c & 0xFF; q[7] = c >> 8;
  uint8_t r[16]; int n = troca(q, r, sizeof(r));
  return n == 8 && crcOk(r, n) && r[1] == 6;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Mudar endereco da caixa preta (ORP): 1 -> 2  (v3) ===");
  rs485.begin(9600, SERIAL_8N1, RS485_RX, RS485_TX);
  delay(1500);   // deixa o transmissor terminar de ligar

  uint16_t v;
  bool em1 = le(1, 0, v);
  bool em2 = le(2, 0, v);

  if (em2 && !em1) {
    Serial.println("\n>>> PRONTO! Caixa preta agora no ENDERECO 2.");
    if (le(2, REG_END, v)) Serial.printf(">>> Registrador 0x%04X = %u (e ele o do endereco).\n", REG_END, v);
    Serial.println(">>> Desligue a fonte, encaixe o borne do transmissor branco e me avise.");
    return;
  }
  if (em1 && em2) { Serial.println("!!! Respondem o 1 e o 2: deixe SO a caixa preta ligada."); return; }
  if (!em1)       { Serial.println("!!! Nada respondeu. Confira os fios e a fonte."); return; }

  // Esta no endereco 1
  if (!le(1, REG_END, v)) { Serial.println("!!! Nao consegui ler 0x0200."); return; }
  Serial.printf("Registrador 0x%04X = %u\n", REG_END, v);

  if (v == 1) {
    bool ok = escreve(1, REG_END, 2);
    delay(300);
    uint16_t lido = 0;
    bool releu = le(1, REG_END, lido);
    Serial.printf("Escrita %s, releitura: %s %u\n", ok ? "aceita" : "sem confirmacao", releu ? "0x0200 =" : "falhou", lido);
    if (releu && lido == 2) {
      Serial.println("\n>>> Gravei 2 no registrador 0x0200.");
      Serial.println(">>> AGORA: desligue a fonte de 12 V, espere 5 s, ligue de novo");
      Serial.println(">>> e aperte RESET na placa. Me mande o que aparecer.");
    } else {
      Serial.println("!!! O aparelho recusou a escrita.");
    }
  } else if (v == 2) {
    Serial.println("\n>>> 0x0200 ja esta em 2, mas o aparelho ainda responde no 1.");
    Serial.println(">>> Desligue a fonte de 12 V (nao so o USB), espere 10 s, ligue de novo");
    Serial.println(">>> e aperte RESET. Se depois disso continuar aparecendo esta mensagem,");
    Serial.println(">>> 0x0200 nao e o endereco: me avise que eu mando o codigo que devolve o 1.");
  } else {
    Serial.printf("!!! 0x0200 vale %u (esperava 1). Nao mexi em nada.\n", v);
  }
}

void loop() {}
