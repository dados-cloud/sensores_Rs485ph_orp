# Ligações

![Visão geral em 3D](img/3d_geral.jpg)

O visualizador interativo fica em `../visualizador-3d/index.html`.

## KC868-A2: bornes de baixo (da esquerda para a direita)

| IN1 | IN2 | A+ | B− | 3V3 | TMP2 | TMP1 | GND | DC+ |
|---|---|---|---|---|---|---|---|---|

- **DC+** é a **entrada de 12 V** da fonte. Os sensores puxam os 12 V do mesmo ponto.
- **A+ / B−** são o RS-485 (no ESP32: RX = GPIO35, TX = GPIO32).
- **3V3, TMP1 e TMP2** ficam livres. Não ligar sensor de 12 V aqui.
| Bornes de baixo do KC868-A2 | Ligado (17/12) |
|---|---|
| ![Bornes do KC868-A2](fotos/kc868_bornes.jpg) | ![KC868-A2 ligado](fotos/kc868_ligado.jpg) |

- Pinos usados no firmware:

| Função | GPIO |
|---|---|
| RS-485 RX / TX | 35 / 32 |
| I2C SDA / SCL (conector branco de 4 pinos) | 4 / 16 |
| Modem 4G (tenta os dois pares) | RX13/TX5 ou RX34/TX13 |
| TMP1 (DS18B20, não usado) | 33 |

## Caixa preta (transmissor de ORP)

![Caixa preta aberta em 3D](img/3d_orp.jpg)

| Bornes por dentro | Caixa e eletrodo |
|---|---|
| ![Bornes da caixa preta](fotos/caixa_preta_bornes.jpg) | ![Caixa preta e eletrodo](fotos/caixa_preta_eletrodo.jpg) |

| Borne da caixa | Fio | Vai em (KC868) |
|---|---|---|
| V+ | vermelho | **DC+** (12 V) |
| G | preto | **GND** |
| T+ (RS-485 A) | amarelo | **A+** |
| T− (RS-485 B) | branco | **B−** |
| AO (4–20 mA) | — | não usado |

O borne **TC**, à esquerda, é a entrada de temperatura da caixa. Os botões **CAL1/CAL2/CAL3** são a calibração interna e **não devem ser usados** (ver calibracao.md).

## Transmissor branco (PH&Temp)

![Transmissor branco em 3D](img/3d_ph.jpg)

| Borne + A − B | Transmissor com a sonda de temperatura |
|---|---|
| ![Borne do transmissor branco](fotos/transmissor_branco_borne.jpg) | ![Transmissor branco](fotos/transmissor_branco.jpg) |

| Borne | Vai em (KC868) |
|---|---|
| + | **DC+** |
| − | **GND** |
| A (verde) | **A+** |
| B (verde) | **B−** |

O borne é **destacável**. Para tirar este transmissor do barramento, basta desencaixar o borne **com a fonte desligada**. Com a fonte ligada, o +12 V e o GND continuam vivos no borne solto.

## Barramento RS-485
- A+ e B− têm **dois fios cada** (os dois transmissores). Puxe de leve cada fio depois de apertar.
- Cada aparelho precisa de um **endereço diferente**: branco = 1, caixa preta = 2.
- Cabo curto de bancada não precisa de resistor de terminação de 120 Ω. Em cabo longo, coloque um nas duas pontas.

## SHT30 (ar)
Vai no conector I2C branco de 4 pinos ao lado do RJ45 (SDA, SCL, 3V3, GND). O endereço é 0x44 ou 0x45.

## Modem 4G (A7670SA)
Encaixado na KC. **Precisa de antena 4G**: sem antena ele não registra de forma confiável e não deve transmitir. Depois de ligar a fonte, ele leva de 15 a 30 s para responder AT.

## Eletrodos

![Eletrodos de pH e ORP](fotos/eletrodos_ph_orp.jpg)

Na foto, o primeiro é o de pH, com bulbo de vidro, e o segundo é o de ORP, com disco de platina.
- **pH**: ponta com bulbo de **vidro** arredondado. **ORP**: ponta com **disco de platina** chato.
- Guardar sempre na tampinha com **KCl 3 M**. Não deixar secar e não guardar em água.

## Cloro no ar (planejado)

![Ligação planejada do ZE03-CL2](img/3d_cloro.jpg)

Ver [sensor-cloro-ze03.md](sensor-cloro-ze03.md).
