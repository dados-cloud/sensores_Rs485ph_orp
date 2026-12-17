# Mapa Modbus (RS-485)

Barramento: **9600 baud, 8N1**. Leitura com a **função 03** (a caixa preta também responde à 04 com os mesmos valores).

## Endereço 1: transmissor branco PH&Temp

| Registrador | Conteúdo | Escala | Observação |
|---|---|---|---|
| 0 | Temperatura da água | ÷10 (245 = 24,5 °C) | **80,0 °C** = sensor de temperatura desconectado |
| 1 | pH (bruto) | ÷10 (72 = 7,2) | **14,0** = sonda desconectada; a calibração é feita no firmware |

Ele também responde a pedidos enviados para os endereços **254 e 255**, como se fossem endereços "universais". Isso apareceu na varredura e não é outro aparelho.

## Endereço 2: caixa preta (ORP)

| Registrador | Valor lido em 17/12 | Interpretação |
|---|---|---|
| 0 | 2582 → 2607 (variando) | **ORP em mV ×10, com sinal** (260,7 mV no KCl). Confirmar na calibração |
| 1 | 322 | desconhecido (fixo) |
| 2 a 8 | ~2233–2244 (fixos) | parecem pontos de calibração (~224 mV). **Não escrever** |
| 9 | 0 | — |
| 0x000A | 0 | — |
| 0x0020 | 2 | provavelmente o código do baud (2 = 9600?), não confirmado |
| 0x0030 | 1776 | desconhecido |
| 0x0050 | 0 | — |
| **0x0200** | 2 | **Endereço Modbus do aparelho** (de fábrica = 1) |

Não existem neste aparelho: 0x0100, 0x0101, 0x07D0, 0x1000, 0x2000, 0x0010, 0x0014.

### Como mudar o endereço da caixa preta
1. Deixe **só a caixa preta** no barramento: desencaixe o borne do transmissor branco com a fonte desligada.
2. Grave `ferramentas/kc868_orp_endereco2/kc868_orp_endereco2.ino`. Ele lê o 0x0200 e, se valer 1, escreve 2 (função 06) e relê.
3. **Desligue a fonte de 12 V**, espere 10 s e ligue de novo. Só apertar o RESET do ESP32 não basta, porque **o endereço só vale depois que a caixa preta é desligada e religada**.
4. Aperte RESET. Deve aparecer `PRONTO! Caixa preta agora no ENDERECO 2`.

Frame de escrita (endereço 1 → 2): `01 06 02 00 00 02 + CRC`.

## Ferramentas de diagnóstico (`ferramentas/`)

| Sketch | Para que serve |
|---|---|
| `kc868_scan_total_rs485` | Varre baud 1200–115200, paridades 8N1/8E1/8O1, endereços 1–255 e funções 03/04 (lê 8 registradores de uma vez) |
| `kc868_teste_id1` | Procura endereços 1–255 lendo **1 registrador por vez**. Mostra os bytes crus, exceções e respostas embaralhadas, e lê os regs 0–3 com as funções 03 e 04 |
| `kc868_orp_endereco2` | Muda a caixa preta do endereço 1 para o 2 (reg 0x0200) |
| `kc868_teste_ph_orp` | Teste final: lê pH/temperatura (end. 1) e ORP (end. 2) a cada 2 s, com contador de falhas |
