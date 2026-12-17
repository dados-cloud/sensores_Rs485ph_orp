# Cloro no ar: Winsen ZE03-CL2

Módulo eletroquímico com uma célula ME3-CL2 sobre uma plaquinha. Os 5 soquetes dourados que vieram no saquinho servem para encaixar o módulo **sem soldar**.

| Módulo | Vista de baixo |
|---|---|
| ![ZE03-CL2](fotos/ze03_cl2.jpg) | ![ZE03-CL2 por baixo](fotos/ze03_cl2_base.jpg) |

![Ligação planejada em 3D](img/3d_cloro.jpg)

## Especificação (manual Winsen ZE03)

| Item | Valor |
|---|---|
| Alimentação | **5 V ± 0,1 V**, < 10 mA |
| Saída digital | UART **TTL 3 V**, 9600 8N1 |
| Saída analógica | VO: 2 V → 0 V para 0 → 20 ppm (depende do laudo do módulo) |
| Pinos | GND, VCC, VO, RXD, TXD |
| Faixa / resolução | 0–20 ppm / 0,1 ppm |
| Resposta (T90) | ≤ 60 s |
| Pré-aquecimento | ≥ 5 min no primeiro uso |

## Protocolo (não é Modbus)
- Por padrão (**envio ativo**), o módulo manda um frame de 9 bytes por segundo: `FF 86 [alto] [baixo] [gás] [casas decimais] 00 00 [checksum]`.
- Para mudar para **pergunta e resposta**, envie `FF 01 78 04 00 00 00 00 83`. A resposta de sucesso é `FF 78 01 00 00 00 00 00 87`.
- Para ler no modo pergunta e resposta, envie `FF 01 86 00 00 00 00 00 79`. A resposta tem o mesmo formato do frame ativo.
- Concentração = (alto × 256 + baixo) × resolução.
- Checksum = complemento de dois da soma dos bytes 1 a 7.

## O que falta para ligar
1. **Step-down 12 V → 5 V** (LM2596, MP1584 ou mini-360) a partir do DC+/GND da KC. Se for ajustável, **regular para 5,0 V com multímetro antes** de ligar o sensor.
   - Não usar o 3V3 (abaixo do mínimo) nem os 12 V direto (queima o módulo).
2. **Uma serial livre.** As 3 UARTs do ESP32 já estão em uso (USB, modem e RS-485). O plano é uma serial por software (biblioteca EspSoftwareSerial) nos bornes **TMP1/TMP2**, com o TX do módulo no RX do ESP32 e vice-versa.
   - Alternativa: um conversor TTL → RS-485 num **barramento separado**. No mesmo barramento dos transmissores ele embaralharia o Modbus.

## Atenção no firmware
O v5/v6 ainda tem `S_CLORO` como sensor **RS-485 Modbus no endereço 4**. **Isso está errado**: o ZE03 não é Modbus. Deixe `TEM_CLORO = false` até implementar a leitura por UART. A faixa de alerta já está no código: `CLORO_AR_ALERTA = 0.5` ppm.
