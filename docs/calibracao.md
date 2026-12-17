# Calibração

A calibração é feita **no firmware**. Você lê o valor **bruto** de cada sensor nas soluções padrão e coloca esses números no v6. Para ler o bruto, use `ferramentas/kc868_teste_ph_orp`, porque o v6 já mostra o valor corrigido.

## Preparação
- Água **destilada ou deionizada** para enxaguar entre as soluções. Água da torneira contamina as soluções.
- Cada solução num **copinho**. Nunca devolver solução usada para o frasco.
- Soluções a ~25 °C.
- Depois de enxaguar, secar **encostando** papel, sem esfregar o bulbo de vidro.
- Sacudir o eletrodo para baixo, como um termômetro, para tirar bolhas da ponta.

## pH: 3 pontos (transmissor branco)
1. Solução **6,86**: esperar estabilizar (1–2 min) e anotar o pH bruto.
2. Enxaguar e repetir na **4,00**.
3. Enxaguar e repetir na **9,18**.
4. No `Joquei_Piscina_v6.ino`, seção **CALIBRACAO DO pH**:
   ```cpp
   const float PH_REAL_ACIDO  = 4.00, PH_LIDO_ACIDO  = <lido na 4,00>;
   const float PH_REAL_NEUTRO = 6.86, PH_LIDO_NEUTRO = <lido na 6,86>;
   const float PH_REAL_BASICO = 9.18, PH_LIDO_BASICO = <lido na 9,18>;
   ```
   A correção usa **duas retas**: ácido–neutro abaixo do neutro e neutro–básico acima. Ela fica exata nos 3 pontos.

Calibração anterior (27/11, bancada): a sonda leu 4,7 / 7,4 / 9,3.

## ORP: 1 ponto (caixa preta)
1. Solução padrão de ORP. O valor está no rótulo, normalmente 222, 256 ou 470 mV a 25 °C.
2. O ORP é mais lento: esperar **3–5 min** até parar de mudar e anotar o valor bruto.
3. No v6, seção **CALIBRACAO DO ORP**:
   ```cpp
   const float ORP_REAL_PADRAO = <rótulo>, ORP_LIDO_PADRAO = <lido>;
   ```
   É uma correção de offset: soma `REAL − LIDO` a toda leitura.

A mesma medição **confirma que o registrador 0 da caixa preta é o ORP**: ele precisa ler perto do valor do rótulo.

### Não usar os botões CAL1/CAL2/CAL3
Não temos o manual Modbus do transmissor, e os botões podem sobrescrever os registradores 2–8 (pontos de calibração interna) de um jeito que não sabemos desfazer. A correção no firmware faz o mesmo papel e pode ser desfeita a qualquer momento.

## Conferência
Grave o v6 e mergulhe de novo numa das soluções. `[pH] corrigido` e `[ORP] corrigido` têm que bater com o rótulo.

## Cuidados com os eletrodos (manuais do fabricante)
- **pH**: 0–14, deriva ≤0,02 pH/24 h. Calibrar com solução a até 3 pH do valor que vai ser medido. Não bater o bulbo. Manter o conector limpo e seco. Vida útil de ~1 ano.
- **ORP**: −1999 a +1999 mV. Calibrar com padrão a até 20 mV do valor a medir. Enxaguar com água deionizada morna.
- Limpeza (pH): óxidos metálicos → HCl diluído (<1 M); óleo → detergente alcalino fraco; proteína → enzima ácida (pepsina).
