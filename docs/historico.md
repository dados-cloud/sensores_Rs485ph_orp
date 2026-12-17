# Histórico e pendências

## Versões do firmware

| Versão | Data | Mudança |
|---|---|---|
| v2 | 27/11 | Transmissor PH&Temp confirmado: end. 1, 9600, função 03, reg 0 = temperatura ×10, reg 1 = pH ×10 |
| v3 | 27/11 | SHT30 do ar na entrada I2C (0x44/0x45) |
| v4 | 27/11 | Calibração do pH em 3 pontos (4,00 / 6,86 / 9,18 → lidos 4,7 / 7,4 / 9,3), correção por duas retas |
| v5 | 27/11 | Regras de envio: a cada 2 h no normal; na hora ao sair ou voltar da faixa (confirmado em 3 leituras de 30 s); a cada 15 min enquanto estiver fora |
| **v6** | 17/12 | ORP (caixa preta) no endereço 2, reg 0 ÷10 com sinal, `TEM_ORP = true`; calibração do ORP por offset; credenciais em `segredos.h` |
| teste Wi‑Fi | 17/12 | v6 de bancada pelo Wi‑Fi (TagoTiP MQTT com o cliente do ESP32), device `kc868a2-teste-bancada`. Recebeu `ACK|OK|6` |

## Faixas e regras (v6)
- pH: 7,2–7,8.
- ORP: 650–800 mV.
- Cloro no ar: alerta a partir de 0,5 ppm.
- Temperatura da água: faixa desligada até o Fábio definir (28–34 °C é provisório).

## Pendências
- [ ] Calibrar o pH (3 pontos) e o ORP (1 ponto). Confirmar que o reg 0 da caixa preta é o ORP.
- [ ] Testar o v6 pela 4G (falta a antena; confirmar com o chefe se dá para usar a antena 4G do gateway EBYTE, a do meio).
- [ ] Cloro no ar (ZE03-CL2): step-down 12 → 5 V, leitura por UART nos bornes TMP1/TMP2 e corrigir o `S_CLORO` no firmware.
- [ ] Definir a faixa da temperatura da água (Fábio).
- [ ] Excluir a Authorization de teste no TagoIO quando acabarem os testes de bancada.
- [ ] Pedidos do Fábio:
  - medidor de corrente no Fastlane (potência, horas de operação, aviso de troca de óleo a cada 500 h);
  - sensor de vazamento na casa de máquinas.
- [ ] Recomendado: migrar para a base do chiller 1.0.13 (guarda os dados na flash se a 4G cair, OTA, parâmetros remotos, relógio, novas tentativas de envio).
