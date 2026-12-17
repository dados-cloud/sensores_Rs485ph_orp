# KC868-A2 — Monitoramento da piscina (Einstein Jóquei)

Uma KC868-A2 (ESP32) lê os sensores da água e do ar da piscina e manda os dados para o TagoIO. Em produção o envio é pela 4G (modem A7670SA). Na bancada também dá para mandar pelo Wi‑Fi.

```
 Transmissor PH&Temp (end. 1) ─┐
                               ├─ RS-485 (A+/B-) ─┐
 Caixa preta ORP     (end. 2) ─┘                  │
                                                  ├─ KC868-A2 ── 4G (A7670SA) ─┐
 SHT30 (ar)          ── I2C (conector branco) ────┘   │                        ├─ TagoIO (TagoTiP MQTT)
                                                      └── Wi‑Fi (só bancada) ──┘
 ZE03-CL2 (cloro no ar) ── UART TTL 5 V ── pendente (precisa de step-down 12→5 V)
```

![Visão geral das ligações em 3D](docs/img/3d_geral.jpg)

## Situação (17/12/2026)

| Item | Status |
|---|---|
| pH + temperatura da água (transmissor branco) | ✅ funcionando, endereço 1 |
| ORP (caixa preta) | ✅ funcionando, endereço 2 (mudado de 1 para 2 em 17/12) |
| Os dois juntos no mesmo RS-485 | ✅ 0 falhas no teste de bancada |
| SHT30 do ar | ✅ funcionando (0x44) |
| Envio para o TagoIO pelo Wi‑Fi (bancada) | ✅ `ACK|OK|6` + painel HTML funcionando |
| Envio pela 4G (v6) | ⏳ falta a antena 4G para testar |
| Calibração do pH e do ORP | ⏳ marcada para 18/12 (precisa de água destilada) |
| Cloro no ar (ZE03-CL2) | ⏳ falta o step-down 12→5 V; **não é RS-485** (ver docs) |

## Estrutura

| Pasta | O que é |
|---|---|
| `firmware/Joquei_Piscina_v6/` | **Firmware de produção** (4G + TagoIO, regras de envio, alarmes de faixa) |
| `firmware/Joquei_Piscina_teste_wifi/` | Versão de **bancada** do v6 pelo Wi‑Fi (sem modem, sem biblioteca extra) |
| `firmware/historico/Joquei_Piscina_v5/` | v5 de 27/11 (antes do ORP), mantido como referência |
| `ferramentas/` | Sketches de diagnóstico do RS-485 (varredura, teste por registrador, troca de endereço, teste dos dois sensores) |
| `painel/` | Painel HTML que lê os dados do device no TagoIO (abrir no navegador do PC) |
| `visualizador-3d/` | **Ligações em 3D**: abra o `index.html` no navegador, gire e aproxime. O código-fonte e o `build.sh` estão em `src/` |
| `docs/` | Ligações, mapa de registradores, calibração, sensor de cloro e lições aprendidas |

## Ligações em 3D

O `visualizador-3d/index.html` tem 4 cenas, cada uma com o passo a passo e a tabela fio a fio. Imagens geradas a partir dele:

| Visão geral | Caixa preta (ORP) aberta |
|---|---|
| ![Visão geral](docs/img/3d_geral.jpg) | ![Caixa preta ORP](docs/img/3d_orp.jpg) |
| **Transmissor branco (pH + temperatura)** | **Cloro no ar (planejado)** |
| ![Transmissor pH](docs/img/3d_ph.jpg) | ![Cloro no ar](docs/img/3d_cloro.jpg) |

### Ligação fio a fio no KC868-A2

| Borne do KC868 | Caixa preta (ORP, end. 2) | Transmissor branco (pH, end. 1) | Fonte |
|---|---|---|---|
| **DC+** | V+ (vermelho) | + | + 12 V |
| **GND** | G (preto) | − | − |
| **A+** | T+ (amarelo) | A (verde) | — |
| **B−** | T− (branco) | B (verde) | — |
| 3V3 · TMP1 · TMP2 | livres | livres | — |

O SHT30 vai no conector I2C branco de 4 pinos ao lado do RJ45. Detalhes e fotos reais em [docs/ligacoes.md](docs/ligacoes.md).

## Como usar o firmware

1. Arduino IDE com o pacote **esp32 by Espressif** (testado com core 3.x). Placa: **ESP32 Dev Module**.
2. Na pasta do sketch, copie `segredos.exemplo.h` para **`segredos.h`** e preencha. O `segredos.h` está no `.gitignore`.
3. Bibliotecas:
   - v6 e histórico: **ModbusMaster** (Doc Walker), **OneWire** e **DallasTemperature** (a DS18B20 não é usada, mas o código ainda inclui).
   - Teste Wi‑Fi e ferramentas: nenhuma.
4. Upload e Serial Monitor em **115200**.

### Credenciais do TagoIO (TagoTiP MQTT)
- Em TagoIO > **Devices** > aba **Authorization** > **Generate** (formato **TagoTiP(s) MQTT**). Ele gera o **Token Hash** de 16 caracteres, que só aparece uma vez.
- `MQTT_USER` recebe os **8 primeiros** caracteres e `MQTT_PASS` os **8 últimos**.
- O **Serial** do device no TagoIO tem que ser igual ao `SERIAL_TAGO` do código:
  - produção: `kc868a2-joquei-piscina`;
  - bancada: `kc868a2-teste-bancada`.

### Painel (`painel/painel_piscina_teste.html`)
Abra com duplo clique no Chrome, cole o **Device Token** do device (não é o hash do MQTT) e clique em **Conectar**. O token fica só no `localStorage` daquele navegador. Sem token, o painel mostra dados de exemplo.

## Segurança
Nunca versionar: senha do Wi‑Fi, Token Hash / Authorization do TagoIO, Device Token, APN/dados do chip (ICCID/IMSI), IP público da empresa. Use sempre o `segredos.h`.

## Documentação
- [docs/ligacoes.md](docs/ligacoes.md): bornes da KC868-A2 e de cada sensor
- [docs/mapa-modbus.md](docs/mapa-modbus.md): endereços, registradores e como mudar o endereço da caixa preta
- [docs/calibracao.md](docs/calibracao.md): calibração do pH (3 pontos) e do ORP (1 ponto)
- [docs/sensor-cloro-ze03.md](docs/sensor-cloro-ze03.md): ZE03-CL2, o que falta para ligar
- [docs/licoes-aprendidas.md](docs/licoes-aprendidas.md): problemas que apareceram e como foram resolvidos
- [docs/historico.md](docs/historico.md): versões e pendências
