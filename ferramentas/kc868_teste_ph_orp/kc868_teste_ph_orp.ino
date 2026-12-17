/*
 * KC868-A2 -> teste de bancada: transmissor branco (pH + temp) + caixa preta (ORP)
 * juntos no mesmo RS-485. Sem modem, sem biblioteca. Le a cada 2 s.
 *
 *   Endereco 1 (branco):     reg 0 = temperatura x10, reg 1 = pH x10 (sem calibracao)
 *   Endereco 2 (caixa preta): reg 0 = ORP em mV x10 (com sinal)
 *
 * 9600 8N1, funcao 03.  RS-485: RX 35 / TX 32.  Serial Monitor: 115200.
 */
#include <HardwareSerial.h>

#define RS485_RX 35
#define RS485_TX 32
HardwareSerial rs485(2);

uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) { c ^= d[i]; for (int b = 0; b < 8; b++) c = (c & 1) ? (c >> 1) ^ 0xA001 : (c >> 1); }
  return c;
}

// Le 1 registrador (funcao 03), ate 3 tentativas
bool le(uint8_t id, uint16_t reg, uint16_t &v) {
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

int ok = 0, falhas = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Teste bancada: pH/temp (end 1) + ORP (end 2) ===");
  rs485.begin(9600, SERIAL_8N1, RS485_RX, RS485_TX);
  delay(1500);
}

void loop() {
  uint16_t t, p, o;
  bool okT = le(1, 0, t); delay(50);
  bool okP = le(1, 1, p); delay(50);
  bool okO = le(2, 0, o);

  Serial.print("temp agua: ");
  if (okT) Serial.printf("%5.1f C", t / 10.0); else Serial.print(" FALHOU ");
  Serial.print("  |  pH (sem calib.): ");
  if (okP) Serial.printf("%4.1f", p / 10.0); else Serial.print("FALHOU");
  Serial.print("  |  ORP: ");
  if (okO) Serial.printf("%6.1f mV", (int16_t)o / 10.0); else Serial.print(" FALHOU ");

  if (okT && okP && okO) ok++; else falhas++;
  Serial.printf("   [ok %d / falhas %d]\n", ok, falhas);
  delay(2000);
}
