/*
 * KC868-A2 -> teste RS-485 em 9600 8N1 (Modbus RTU), sem biblioteca
 *
 * 1) Procura enderecos 1 a 255 lendo 1 registrador por vez (funcao 03, reg 0).
 *    Aceita tambem resposta de "excecao" (5 bytes) = o aparelho existe, so recusou o pedido.
 * 2) Depois le, a cada 3 s, os registradores 0 a 3 (funcoes 03 e 04) de cada aparelho achado,
 *    um por vez, mostrando os bytes crus (hex).
 *
 * RS-485 do KC868-A2: RXD = GPIO35, TXD = GPIO32.  Serial Monitor: 115200.
 */
#include <HardwareSerial.h>

#define RS485_RX 35
#define RS485_TX 32
HardwareSerial rs485(2);

uint8_t ids[16]; int nIds = 0;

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
  while (millis() - ini < 200) {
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

void hex(const uint8_t *r, int n) {
  Serial.print("   bytes:");
  for (int i = 0; i < n; i++) Serial.printf(" %02X", r[i]);
  Serial.println();
}

const char *nomeExcecao(uint8_t e) {
  switch (e) {
    case 1: return "funcao nao suportada";
    case 2: return "registrador nao existe";
    case 3: return "quantidade invalida";
    default: return "outro erro";
  }
}

// Le 1 registrador e explica o que voltou
void leUm(uint8_t id, uint8_t func, uint16_t reg) {
  uint8_t r[32];
  int n = pedir(id, func, reg, 1, r, sizeof(r));
  Serial.printf("  end %u func %02u reg %u: ", id, func, reg);
  if (n == 0) { Serial.println("sem resposta"); return; }
  if (!crcOk(r, n)) { Serial.printf("RESPOSTA EMBARALHADA (%d bytes)\n", n); hex(r, n); return; }
  if (r[0] != id) { Serial.printf("respondeu outro endereco (%u)\n", r[0]); hex(r, n); return; }
  if (r[1] == (func | 0x80)) { Serial.printf("excecao %u (%s)\n", r[2], nomeExcecao(r[2])); return; }
  if (r[1] == func && n >= 7) {
    uint16_t v = (r[3] << 8) | r[4];
    Serial.printf("%5u  /10=%.1f  /100=%.2f\n", v, v / 10.0, v / 100.0);
    return;
  }
  Serial.println("formato inesperado"); hex(r, n);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Teste RS-485 9600 8N1 (1 registrador por vez) ===");
  rs485.begin(9600, SERIAL_8N1, RS485_RX, RS485_TX);
  delay(100);

  Serial.println("Procurando enderecos 1 a 255 (uns 30 s)...");
  uint8_t r[32];
  for (uint16_t id = 1; id <= 255; id++) {
    int n = pedir((uint8_t)id, 3, 0, 1, r, sizeof(r));
    if (n == 0) { delay(30); n = pedir((uint8_t)id, 4, 0, 1, r, sizeof(r)); }
    if (n == 0) continue;
    bool ok = crcOk(r, n) && r[0] == id;
    Serial.printf("*** endereco %u respondeu (%d bytes)%s\n", (unsigned)id, n, ok ? "" : " - EMBARALHADO");
    hex(r, n);
    if (nIds < 16) ids[nIds++] = (uint8_t)id;
  }
  Serial.printf("\nAparelhos que responderam: %d\n", nIds);
  if (!nIds) Serial.println("Nada respondeu em 9600 8N1.");
}

void loop() {
  if (!nIds) { delay(1000); return; }
  Serial.println("\n----------");
  for (int k = 0; k < nIds; k++)
    for (uint8_t func : {3, 4})
      for (uint16_t reg = 0; reg <= 3; reg++) { leUm(ids[k], func, reg); delay(80); }
  delay(3000);
}
