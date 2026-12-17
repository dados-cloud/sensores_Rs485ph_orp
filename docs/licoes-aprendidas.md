# Lições aprendidas (17/12/2026)

## Dois aparelhos no mesmo endereço
**Sintoma:**
- no v5, "pH não respondeu" e "Temp. água não respondeu" **alternando** (às vezes um, às vezes o outro);
- na varredura, frames inválidos e embaralhados no endereço 1, misturando respostas boas (`01 03 02 00 F6…`) com exceções (`01 83 01 80 F0`).

**Causa:** a caixa preta saiu de fábrica no **endereço 1**, o mesmo do transmissor branco. Os dois respondiam juntos.

**Solução:** tirar o transmissor branco do barramento, mudar a caixa preta para o endereço 2 (reg 0x0200) e religar o branco.

## Exceção Modbus não é "frame inválido"
Uma resposta de **5 bytes** com função `0x83` é **exceção**: o aparelho existe e recusou o pedido. Por exemplo, a exceção 02 aparece quando o registrador não existe ou quando se pede quantidade demais. A varredura antiga pedia 8 registradores de uma vez e tratava a exceção como erro. O `kc868_teste_id1` lê **um registrador por vez** e explica cada exceção.

## Troca de endereço só vale depois de religar o aparelho
Depois de escrever o novo endereço, a caixa preta **continua no endereço antigo até desligar e ligar a fonte de 12 V**. Gravar código ou apertar RESET reinicia só o ESP32, não o transmissor.

## Modem sem resposta logo depois de ligar
O A7670SA leva de 15 a 30 s para responder AT depois que a fonte liga, e o firmware espera só 10 s. Com a fonte ligada há mais de 30 s, aperte RESET.

## TagoTiP MQTT fecha a conexão depois do envio
Depois do `ACK|OK|n`, o servidor pode fechar a conexão (`transport_read(): EOF`). O cliente reconecta sozinho. Isso **não** é erro de usuário/senha: com credencial errada não vem `ACK|OK`.

## Bolhas no KCl
Bolhas paradas nas tampinhas são ar dissolvido saindo da solução, por manuseio ou aquecimento. Elas não fazem mal na armazenagem. Antes de medir, sacudir o eletrodo para baixo, porque bolha na ponta deixa a leitura instável.

## Sensor de cloro não é RS-485
O ZE03-CL2 usa UART TTL de 3 V e precisa de 5 V. O código antigo supunha Modbus no endereço 4. Ver `sensor-cloro-ze03.md`.
