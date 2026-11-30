# Fotômetro M5 — Especificação

Versão do documento: 0.2 (2026-11-29). Fonte de verdade das regras gerais: `CLAUDE.md`. Este documento detalha o comportamento esperado do firmware e fecha as lacunas do `CLAUDE.md`.

## 1. Escopo

Fotômetro de luz incidente para fotografia analógica: M5StickC Plus + BH1750 (módulo GY-302). O usuário fixa dois de três parâmetros (ISO, abertura, velocidade) e o aparelho calcula o terceiro.

Fora do escopo: luz refletida/spot, flash, Wi-Fi/BT, perfis de reciprocidade (ideia futura).

## 2. Hardware alvo

| Item | Valor |
|---|---|
| Placa | M5StickC Plus (ESP32-PICO-D4), USB-serial **FT232** em `/dev/ttyUSB0` (confirmado no aparelho deste projeto; o `CLAUDE.md` cita CH9102, que é de outra revisão) |
| Sensor | GY-302 (BH1750FVI), endereço 0x23 (ADDR no GND). Atual: placa própria no conector do HAT, SDA = G26, SCL = G0 (pino de boot: só SCL; os pull-ups de 4,7 kΩ do módulo o mantêm alto), alimentado pelo 3V3. Detecção automática dos pinos no boot e após medição com erro: HAT G26/G0 → Hat DLight oficial G0/G26 → Grove G32/G33, ~1 ms por candidato sem sensor; pinos achados guardados em RTC |
| Botões | A = G37, B = G39, PWR = AXP192 |

O sensor ainda não está montado. O firmware tem que funcionar sem ele: mostra **SEM SENSOR** na medição e permite todo o resto (menu, configurações, telas). Para desenvolver sem o sensor, o build E2E injeta lux pela serial (seção 11).

## 3. Matemática de exposição (`lib/exposure`)

### 3.1 EV

```
EV100     = log2(lux · 100 / C)          C = 250 (sem domo) | 330 (com domo)
EV100_ef  = EV100 + offset[difusor] − comp
```

- `offset[difusor]`: calibração, em EV, separada por difusor.
- `comp`: compensação; +1 EV = mais exposição.
- `lux ≤ 0` (escuro total ou sensor coberto): resultado é UNDER no limite da escala, sem EV numérico (tela mostra `EV --`).

### 3.2 Escalas (índices em terços)

Todas as escalas são guardadas como **índices inteiros** com valor exato em potência de 2 e rótulo nominal. Os cálculos usam sempre o valor exato; o rótulo só aparece na tela.

| Escala | Valor exato | Índices | Rótulos |
|---|---|---|---|
| Abertura | `N = 2^(k/6)` | k = 0 … 30 (31 valores) | 1, 1.1, 1.2, 1.4, 1.6, 1.8, 2, 2.2, 2.5, 2.8, 3.2, 3.5, 4, 4.5, 5, 5.6, 6.3, 7.1, 8, 9, 10, 11, 13, 14, 16, 18, 20, 22, 25, 29, 32 |
| Velocidade | `t = 2^(−k/3)` s | k = −15 … 36 (52 valores) | 30", 25", 20", 15", 13", 10", 8", 6", 5", 4", 3.2", 2.5", 2", 1.6", 1.3", 1", 0.8", 0.6", 0.5", 0.4", 0.3", 1/4, 1/5, 1/6, 1/8, 1/10, 1/13, 1/15, 1/20, 1/25, 1/30, 1/40, 1/50, 1/60, 1/80, 1/100, 1/125, 1/160, 1/200, 1/250, 1/320, 1/400, 1/500, 1/640, 1/800, 1/1000, 1/1250, 1/1600, 1/2000, 1/2500, 1/3200, 1/4000 |
| ISO | `ISO = 100 · 2^(k/3)` | k = −12 … 18 (31 valores) | 6, 8, 10, 12, 16, 20, 25, 32, 40, 50, 64, 80, 100, 125, 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1250, 1600, 2000, 2500, 3200, 4000, 5000, 6400 |

### 3.3 `solve()`

```cpp
enum class Mode { Shutter, Aperture, Iso };   // parâmetro calculado
struct Solution {
    int   index;        // índice na escala do parâmetro calculado (já limitado)
    float exact;        // valor exato calculado, antes de arredondar/limitar
    float roundErrEv;   // erro do arredondamento em EV (seção 3.4)
    Flag  flag;         // None | Over | Under
    float outOfRangeEv; // EV que faltam até a escala (> 0 só com OVER/UNDER)
};
Solution solve(Mode mode, float ev100ef, int isoIdx, int apertureIdx, int shutterIdx);
```

Fórmulas (S = ISO/100):

| Modo | Fórmula |
|---|---|
| Shutter | `t = N² / (2^EV100_ef · S)` |
| Aperture | `N = sqrt(t · 2^EV100_ef · S)` |
| Iso | `ISO = 100 · N² / (t · 2^EV100_ef)` |

O cálculo é feito no domínio de EV (log2), não em segundos/f-number, para o arredondamento ser simétrico em terços.

- Com OVER/UNDER, `roundErrEv` é 0: só `outOfRangeEv` vale.
- Sem luz (`lux ≤ 0`), o app passa `ev100ef = −∞`: o resultado é UNDER no limite, com `outOfRangeEv = +∞` (a tela mostra só `UNDER`).
- Um valor exato até meio terço além do limite arredonda para o limite, sem flag.

### 3.4 Arredondamento e erro

- Arredonda para o índice mais próximo em EV (empate: índice de mais exposição).
- `roundErrEv` = exposição do valor sugerido − exposição do valor exato, em EV. Positivo = o valor sugerido **expõe mais** que o exato.
- A tela mostra `+0.2` / `-0.1` (1 casa) quando `|roundErrEv| ≥ 0.05`; senão não mostra nada.

### 3.5 Fora da faixa

| Modo | OVER (luz demais) | UNDER (luz de menos) |
|---|---|---|
| Shutter | mais rápido que 1/4000 | mais lento que 30" |
| Aperture | maior que f/32 | menor que f/1 |
| Iso | menor que ISO 6 | maior que ISO 6400 |

Com OVER/UNDER: mostra o valor-limite, a flag invertida e `outOfRangeEv` (ex.: `OVER 2.3`).

### 3.6 Casos de referência (testes obrigatórios)

- Sol pleno: EV100 = 15, ISO 100, f/16 → 1/125 (o valor exato do índice é 1/128, então o erro é 0).
- EV100 = 0, ISO 100, f/1 → 1".
- ISO 100, 400 e 3200 nos três modos.
- Limites: OVER e UNDER em cada modo; sinal da compensação; C de plano × domo.

## 4. BH1750 (`lib/bh1750`)

### 4.1 Parte pura

- `lux = raw / 1.2 · 69 / MTreg` (H-Res); H-Res2: divide por 2 a mais.
- Auto-range:
  1. Leitura de sondagem: H-Res one-time, MTreg 69 (~120 ms).
  2. `raw > 60000` → leitura final em H-Res, MTreg 31.
  3. lux < 10 → leitura final em H-Res2, MTreg 254 (~440 ms).
  4. Senão → a sondagem já é a leitura final.
- **Exceção conhecida ao mínimo de 120 ms:** MTreg 31 integra ~54 ms, menos que o necessário para fazer a média do flicker de 120 Hz. Aceito porque só acontece com luz acima de ~55 mil lux (sol direto), onde não há luz artificial relevante.

### 4.2 Driver

- Fala com o barramento por uma interface fina `II2cBus` (write/read de bytes), com fake para testes.
- Comandos: Power On 0x01, Power Down 0x00, H-Res one-time 0x20, H-Res2 one-time 0x21, MTreg alto `0x40 | (mt >> 5)`, MTreg baixo `0x60 | (mt & 0x1F)`.
- **Não bloqueante:** máquina de estados `start() → poll(nowMs)` que retorna "ocupado" ou o resultado. O tempo de espera é o **máximo do datasheet** (180 ms em MTreg 69) escalado pelo MTreg e arredondado para cima: 81 ms (MTreg 31), 180 ms (69), 663 ms (254). O modo one-time não tem sinal de "pronto", então esperar o típico (120 ms) mais uma margem pequena arriscaria ler um valor velho. Pior caso de uma medição completa: 180 + 663 ≈ 0,85 s, em pouca luz.
- Antes de cada medição: Power On → MTreg alto → MTreg baixo → comando one-time (o one-time desliga o chip sozinho no fim).
- Leitura com `raw > 60000` mesmo em MTreg 31 → `saturated = true` (acima de ~110 mil lux).
- Erro de I²C (NACK) → `Status::Error`; a UI mostra SEM SENSOR.

## 5. Interface (`lib/ui` + `lib/app`)

### 5.1 Tela de medição

Layout em paisagem (240×135):

```
┌──────────────────────────────────────┐
│ DOMO   COMP +1/3               [87%]│   difusor, compensação (se ≠ 0), bateria
│                                      │
│ ISO 400              f/5.6           │   fixos (verde escuro, fonte normal)
│                                 CALC │
│ 1/250                          VELOC │   calculado (verde, fonte grande) e qual é
│ +0.2 EV                          MEM │   erro de arredondamento; MEM = leitura restaurada
│ EV100 12.3  [SAT]     [ OVER 1.7 ]   │   EV, saturação e flag (invertidas)
└──────────────────────────────────────┘
```

- Antes da primeira medição após ligar: mostra a última leitura da memória RTC (se acordou do deep sleep) ou `EV100 --`.
- Leitura restaurada da RTC: valor calculado em verde escuro e `MEM` até a próxima medição.
- Durante a medição: `...` no lugar do EV e o valor calculado em verde escuro.
- Erro do sensor: o resultado anterior é apagado (o valor vira `--`).
- Sem sensor: `SEM SENSOR` invertido no lugar do EV.
- Bateria < 10%: ícone invertido.

### 5.2 Botões

| Contexto | A clique | A longo | B clique | B longo | PWR clique |
|---|---|---|---|---|---|
| Medição | medir e congelar | próximo nível de brilho (salvo) | troca o parâmetro calculado | abre o menu | ajuste rápido do 1º valor fixo |
| Ajuste rápido | + 1 terço | encerra o ajuste e passa o brilho | − 1 terço | encerra o ajuste e abre o menu | 2º valor fixo; no 2º, encerra |
| Menu (navegando) | entra/edita o item (em SAIR: volta à medição) | em DESLIGAR: desliga | próximo item | sai do menu | item anterior |
| Menu (editando) | + 1 passo | — | confirma e volta | confirma e sai do menu | − 1 passo |
| Apoie | volta | — | alterna QR | — | — |
| Sobre / Debug | volta | — | — | — | — |

- Clique longo: ≥ 700 ms.
- Todo pressionamento reinicia o timer de inatividade.
- PWR longo (6 s) continua sendo o desligamento por hardware do AXP192.
- **Ajuste rápido:** o valor fixo selecionado aparece invertido e a base mostra `A:+  B:-  PWR:prox`. Encerra com PWR depois do 2º valor, com 4 s sem botões (`kQuickEditTimeoutMs`) ou ao dormir; ao encerrar, salva na NVS se algo mudou. Enquanto ele está aberto, o A não mede.

### 5.3 Troca de modo (B clique)

Ordem: calcula velocidade → abertura → ISO → velocidade. O parâmetro que passa a ser fixo assume o último valor calculado (arredondado e limitado), se houver leitura; senão mantém o valor salvo. Assim a tela continua coerente com a mesma luz.

### 5.4 Menu

Itens, em ordem:

| Item | Valores | Padrão |
|---|---|---|
| ISO, Abertura, Velocidade (sempre os três; o calculado mostra `CALC` e não abre para edição) | escala de terços | ISO 400, f/8, 1/125 |
| Compensação | −3 … +3 EV em 1/3 | 0 |
| Difusor | PLANO / DOMO | PLANO |
| Calibração do difusor atual (rótulo `CALIB PLANO` / `CALIB DOMO`) | −3.0 … +3.0 EV em passos de 0.1 | 0.0 |
| Timeout | 5, 10, 20, 30, 60 s, nunca | 10 s |
| Brilho | 10, 25, 50, 75, 100% | 50% |
| Idioma (`LANGUAGE` / `IDIOMA`) | ENGLISH / PORTUGUES; o menu muda na hora | ENGLISH |
| Apoie | abre a tela de QR | — |
| Sobre | abre a tela Sobre | — |
| Debug | abre a tela de debug | — |
| Desligar | A longo desliga por completo (`M5.Power.powerOff()`); o clique não faz nada | — |
| Sair | volta à tela de medição | — |

Cada alteração é salva na NVS ao confirmar o item (não a cada passo, para poupar a flash). Se o timeout de inatividade vencer no meio de uma edição, a edição é confirmada e salva antes de dormir.

O cabeçalho mostra a posição (`MENU 4/14`) e as dicas dos botões; durante a edição, o valor aparece entre `< >`.

### 5.5 Outras telas

- **Sobre:** "Fotômetro M5", versão (`FOTOMETRO_VERSION`), "Rômulo Fernandes Evangelista", "MIT / CC BY 4.0", URL do GitHub.
- **Debug:** tensão e corrente da bateria (`getBatteryVoltage`, `getBatteryCurrent`), nível bruto e suavizado, carregando sim/não, último `raw`, MTreg, modo H-Res/H-Res2, lux. Atualiza a cada 1 s. Pelo contador de carga (coulômetro) do AXP192: corrente média do último deep sleep (`SONO … mA … h`, só para sonos ≥ 10 min, porque uma contagem vale ~0,36 mAh) e mAh descarregados desde a última carga (`DESC … mAh`; o contador zera enquanto carrega).
- **Apoie:** seção 9.

### 5.6 Tema

Constantes em `theme.h`: fundo `0x0000`, principal `0x07E0`, secundário `0x03E0`, destaques invertidos. Nenhuma outra cor, exceto os QR codes.

### 5.7 Rotação

IMU decide entre as duas orientações de paisagem (rotação 1 e 3), com histerese (troca só com |aceleração no eixo curto (X)| > 0,5 g por 500 ms). Retrato fica fora. **Conferir no aparelho** que o X é mesmo o eixo que leva a gravidade em paisagem.

## 6. Configurações (`lib/settings`)

- Struct `Settings` com: `mode`, `isoIdx`, `apertureIdx`, `shutterIdx`, `compThirds` (int), `diffuser`, `calTenths[2]` (int, por difusor), `timeoutIdx`, `brightnessIdx`, `schemaVersion`.
- Funções puras: `defaults()`, `validate(Settings) → Settings` (cada campo inválido volta ao padrão, os outros ficam).
- Persistência por interface `IKeyValueStore` (get/put int) com implementação `Preferences` (namespace `fotometro`) e fake nos testes.
- Mudança de `schemaVersion` → campos desconhecidos voltam ao padrão.

## 7. Energia (`lib/power`)

### 7.1 Parte pura

- **Timer de inatividade:** `InactivityTimer(timeoutMs | NEVER)`, `onButton(now)`, `expired(now)`. Tratar overflow de `millis()`.
- **Suavização da bateria:** média móvel de 8 amostras, uma amostra por 2 s; ícone atualizado a cada 5 s. Ignorar amostras durante a medição do BH1750.

### 7.2 No aparelho

- Boot: `setCpuFrequencyMhz(80)`, brilho da NVS.
- Wi-Fi e BT: ficam desligados porque o firmware nunca inicializa as pilhas (nem as linka). Chamar `WiFi.mode(WIFI_OFF)` e `btStop()` foi testado e custa ~570 KB e ~130 KB de flash (de 41% para 85% da partição), sem ganho: os rádios do ESP32 só ligam quando as pilhas são iniciadas. O `CLAUDE.md` e o `AGENTS.md` registram essa decisão.
- Aviso: nos últimos 2 s antes de dormir, o brilho cai para 1/4; qualquer botão restaura.
- Antes de dormir: confirmar e salvar uma edição em andamento → BH1750 Power Down → salvar último resultado em `RTC_DATA_ATTR` → `EVT sleep` na serial → desligar a saída 5 V da Grove (`M5.Power.setExtOutput(false)`, corta o GY-302) → apagar backlight e tela → `esp_sleep_enable_ext0_wakeup(GPIO_NUM_37, 0)` → `esp_deep_sleep_start()`.
- Ao acordar: religar os 5 V, esperar ≥ 10 ms antes do primeiro comando ao BH1750, mostrar a última leitura da RTC (com `MEM`; a leitura completa, incluindo raw/MTreg, vai também para a tela Debug). O clique de A que acordou o aparelho **não** dispara medição.

## 8. Arquitetura

```
src/main.cpp            setup/loop: lê hardware, alimenta lib/app, desenha
lib/config/             config.h (pinos, endereço, C, limites, timeouts) e theme.h — só headers
lib/exposure/           escalas, solve(), formatação de valores (C++ puro)
lib/bh1750/             conversão e auto-range (puros) + driver sobre II2cBus
lib/settings/           Settings, defaults, validate (puros) + loja NVS
lib/power/              timer de inatividade, média da bateria (puros) + sleep/brilho
lib/app/                máquina de estados da UI (pura): eventos → estado
lib/ui/                 desenho das telas com M5Unified (lê o estado do app)
lib/donate/             buildPixPayload(), CRC16 (C++ puro)
test/test_*/            testes Unity native
test/test_device_*/     testes no aparelho
e2e/                    pytest + pyserial
```

- `lib/app` é um acréscimo à estrutura do `CLAUDE.md`: a lógica de telas, menu e troca de modo vira uma máquina de estados pura, testável no env `native`. `src/main.cpp` fica só com a cola de hardware.
- Nenhuma alocação dinâmica no loop; strings em buffers fixos.
- Loop sem `delay()` longo: `M5.update()`, eventos de botão, `poll()` do sensor, redesenho só quando o estado muda.

## 9. Doações (`lib/donate` + tela Apoie)

- `crc16CcittFalse()` e `buildPixPayload(key, name, city)` conforme a tabela do `CLAUDE.md`. Payload esperado (sem o CRC final):
  `00020126440014br.gov.bcb.pix0122rsendoromulo@gmail.com5204000053039865802BR5920ROMULO F EVANGELISTA6007ITAPEMA62070503***6304`
- Payload completo: `…6304124F` (129 caracteres). Referência: `binascii.crc_hqx(payload, 0xFFFF)` do Python (CRC16-CCITT-FALSE), independente da implementação em C++.
- Testes: CRC de `"123456789"` = `29B1`; campos em ordem com tamanhos coerentes e sem o campo 54; payload completo igual ao de referência; nome > 25, cidade > 15 e buffer pequeno rejeitados.
- Ordem das páginas: **Pix primeiro**, depois Buy Me a Coffee (B alterna, A volta).
- O payload do Pix (129 caracteres) pede QR versão 6 (41 módulos): com a zona de silêncio de 4 módulos, o máximo em 135 px de altura é 2 px por módulo. O de Buy Me a Coffee (versão 3) fica com 3 px.
- Tela: QR preto no branco, zona de silêncio ≥ 4 módulos, maior tamanho que couber (em paisagem: altura de 135 px menos a legenda), legenda verde embaixo. No QR do Pix, mostra também `rsendoromulo@gmail.com`.

## 10. Testes

Conforme a pirâmide do `CLAUDE.md`. Específicos deste projeto:

- Env `native`: um diretório por módulo (`test_exposure`, `test_bh1750`, `test_settings`, `test_power`, `test_app`, `test_donate`).
- Env no aparelho: os testes que dependem do BH1750 são **pulados** (`TEST_IGNORE`) se não houver ACK em 0x23, até a placa existir.

## 11. Hooks de teste (build E2E)

- Env `m5stickc-plus-e2e` com `-DFOTOMETRO_TEST_HOOKS`; tudo sob `#ifdef`.
- Comandos e JSON de `state?` exatamente como na tabela do `CLAUDE.md`. Campos do JSON:
  `mode` ("shutter"|"aperture"|"iso"), `iso` (número), `n` (número), `t` (segundos, número), `ev` (EV100_ef ou `null`), `flag` ("none"|"over"|"under"), `diffuser` ("flat"|"dome"), `battery` (%), `brightness` (%), `timeout` (s, 0 = nunca).
- Campos extras, para os testes navegarem: `comp` (terços), `screen` ("measure"|"menu"|"support"|"about"|"debug"), `menu` (índice do item), `editing` (bool), `measure` ("none"|"measuring"|"valid"|"nosensor"). `iso`, `n` e `t` são os valores **exatos** dos índices (ex.: `t` = 0.0078125 para 1/125); o parâmetro calculado é `null` sem leitura.
- Também: `press PWR`, `long A`, `long PWR`. Cada comando responde `OK` ou `ERR <motivo>`; `state?` responde só a linha JSON.
- Eventos: `EVT boot`, `EVT wake`, `EVT measure`, `EVT sleep`, `EVT button`, `EVT rotation`. Os eventos saem também no build normal (custam só a serial); os comandos, não.
- Os E2E voltam as configurações do aparelho ao padrão.
- Com `lux <valor>` ativo, o driver real não é usado, então os E2E funcionam sem o sensor montado.

## 12. Build, versão e release

- `FOTOMETRO_VERSION` como build flag única no `platformio.ini` (começa em `0.1.0`).
- `-Wall -Wextra` nos envs; `pio check` sem defeitos de severidade média ou alta.
- `scripts/release.sh`: build, offsets lidos do build, `esptool.py merge_bin`, gera `fotometro-m5-vX.Y.Z.bin`.
- Página ESP Web Tools em `web/` (manifesto + `index.html`), para GitHub/Codeberg Pages.
- CI: GitHub Actions e Forgejo Actions com `pio run` e `pio test -e native`.

## 13. Decisões fechadas (2026-11-29)

1. **Botões no menu:** PWR (clique curto) = "−" na edição e "item anterior" na navegação.
2. **Troca de modo:** o parâmetro que passa a fixo assume o último valor calculado (arredondado e limitado); sem leitura, mantém o valor salvo.
3. **Faixas:** compensação de −3 a +3 EV em terços; calibração de −3,0 a +3,0 EV em passos de 0,1.
4. **Rotação:** só as duas orientações em paisagem (rotação 1 e 3), com histerese.
5. **Clique que acorda:** só acorda, não mede.
6. **EV mostrado:** EV100 corrigido (`EV100_ef`).
7. **Brilho:** níveis de 10, 25, 50, 75 e 100%, padrão 50% (decisão do Rômulo, 2026-11-30).
8. **Pinos do sensor:** detecção automática (HAT G26/G0, Hat DLight G0/G26, Grove G32/G33) no boot e após medição com erro (2026-11-30).
9. **Idioma da tela:** inglês (padrão) ou português, item `LANGUAGE`/`IDIOMA` no menu, salvo na NVS (chave `lang`). Textos sem acentos; cada texto é escrito nas duas línguas em `i18n::tr()` (2026-11-30).
