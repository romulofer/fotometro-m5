# CLAUDE.md — Fotômetro M5

Repositórios (o mesmo código nos dois):
- GitHub: https://github.com/romulofer/fotometro-m5
- Codeberg: https://codeberg.org/legendaryredfox/fotometro-m5

## Visão geral

**Fotômetro M5** é um fotômetro de **luz incidente** para fotografia analógica, feito com M5StickC Plus + BH1750.

- O usuário **fixa dois dos três parâmetros** (ISO, velocidade, abertura) e o fotômetro **calcula o terceiro**. Ele lê a iluminância (lux) com um BH1750 e mostra o EV e combinações de abertura e velocidade para o ISO escolhido.

- Modo de medição: **incidente** (o refletido/spot foi descartado; ver "Decisões").
- Difusor: **configurável** entre "sem domo" (sensor nu, que funciona como disco plano) e "com domo". Cada modo tem sua própria constante C e seu próprio offset de calibração.
- Sem medição de flash (o BH1750 é lento demais para pulsos de ~1 ms).

## Primeira sessão no Claude Code: gerar o AGENTS.md

Se o repositório ainda **não tiver um `AGENTS.md`**, criar um na raiz antes de começar outras tarefas. Ele é o guia para qualquer agente de IA (Codex, Gemini, Copilot etc.) que trabalhe no projeto.

- Fonte: este CLAUDE.md. O AGENTS.md é uma versão **independente de ferramenta** e mais enxuta, em inglês.
- Conteúdo mínimo:
  - Visão geral do projeto (o que é, hardware, modos de cálculo)
  - Estrutura de pastas e responsabilidade de cada módulo
  - Comandos: build, gravar, testes (`native`, no aparelho, E2E), `pio check`
  - Regras de código e testes (funções puras em `lib/`, sem Arduino em `lib/exposure`, testes junto com cada mudança)
  - **Regra de autoria do git**: o único autor é Rômulo Fernandes Evangelista; agentes não fazem commit/push e não adicionam atribuição a IA
  - Regra do token do Codeberg (nunca ler, exibir ou versionar)
  - Licença (MIT / CC BY 4.0) e cabeçalho SPDX
  - Regra do README nas 7 línguas
- Não copiar detalhes que só interessam ao Claude Code.
- Quando uma regra mudar aqui, atualizar o AGENTS.md também (e vice-versa). Em caso de conflito, o CLAUDE.md vale para o Claude Code.
- Como em todo o resto: preparar o arquivo e deixar o commit para o Rômulo.

## Hardware

| Item | Detalhes |
|---|---|
| MCU | M5StickC Plus (ESP32-PICO-D4, tela ST7789 de 135×240, IMU MPU6886, bateria de 120 mAh) |
| Sensor | Módulo **GY-302 (BH1750FVI, 3–5 V)** numa **placa própria soldada**, ligado por I²C pelo conector do HAT. O **Hat DLight** oficial da M5Stack (SDA = G0, SCL = G26, o contrário) também funciona sem mudar nada |
| Ligação | **Atual: conector do HAT, SDA = G26, SCL = G0, VCC no 3V3** (pull-ups do GY-302). **Detecção automática:** no boot (e quando uma medição falha) o firmware testa, nesta ordem, HAT G26/G0, Hat DLight G0/G26 e Grove G32/G33, e usa o primeiro onde o BH1750 responde; os pinos achados ficam na memória RTC para o próximo boot. Lista em `config::kI2cCandidates` (`lib/config/config.h`) |
| Endereço I²C | 0x23 (**ADDR ligado ao GND**) |
| Botões | A (frontal, G37), B (lateral, G39), Power (via AXP192) |

### Placa do sensor

- Módulo escolhido: **GY-302**. Ele já traz um regulador de 3,3 V (marcação "662K", da família XC6206) e os componentes passivos, e os pull-ups de 4,7 kΩ no SDA/SCL (marcação `472`, ligados ao 3,3 V do regulador), além de 1 kΩ (`102`) no ADDR. No HAT ele vai no **3V3**; na Grove, pode ir direto nos **5 V**.
- Pinos do GY-302: **VCC, GND, SCL, SDA, ADDR**.
  - VCC → 3V3 do HAT (na Grove: 5 V); GND → GND.
  - SDA → G26; SCL → G0 (conector do HAT). Com a Grove: SDA → G32; SCL → G33.
  - No conector do HAT: o G0 decide o modo de boot (nível baixo no reset = modo de gravação). Por isso ele leva o **SCL**, que só o ESP32 controla (um BH1750 preso no meio de uma transferência segura o SDA, nunca o SCL), com os pull-ups do próprio GY-302 (um 4,7 kΩ extra entre G0 e 3V3 é opcional), e o sensor é alimentado pelo **3V3**, nunca pelo 5V OUT. O firmware ainda solta o barramento no boot (9 pulsos de clock).
  - ADDR → **GND** (endereço 0x23). Ligar explicitamente, não deixar flutuando.
- Pull-ups do I²C: o GY-302 usado já tem os resistores. Se outro módulo não tiver (conferir a marcação `472` ou medir SDA ↔ SCL com tudo desligado: ~9 kΩ), colocar 4,7 kΩ ligados a **3,3 V**.
- Soldar o GY-302 na placa com o **sensor virado para fora**, sem nenhum componente mais alto em volta que possa sombreá-lo.
- Montar o sensor rente ou saltado em relação à borda da placa/case, para não sombrear em ângulos rasos. Deixar espaço para encaixar o domo por cima.
- Conector: fios da placa para o conector do HAT. Alternativa: cabo Grove (4 pinos: GND, VCC 5 V, SDA, SCL), sem recompilar (detecção automática).

## Toolchain

- **PlatformIO** com o framework Arduino (ESP32).
- Biblioteca de placa: **M5Unified** (preferível à antiga `M5StickCPlus`).
- BH1750: driver próprio e simples via `Wire`, porque precisamos controlar o MTreg diretamente. Usar uma lib só se ela expuser o MTreg.
- Ambiente de desenvolvimento: Linux Mint.

### platformio.ini (base)

```ini
[env:m5stickc-plus]
platform = espressif32
board = m5stick-c            ; serve também para o M5StickC Plus
framework = arduino
monitor_speed = 115200
upload_speed = 1500000       ; baixar para 115200 se o upload falhar
lib_deps =
    m5stack/M5Unified
build_flags =
    -DCORE_DEBUG_LEVEL=0

[env:native]
platform = native
test_framework = unity
build_src_filter = -<*>      ; não compila o src/ (que depende de Arduino) no host
```

### Comandos

| Ação | Comando |
|---|---|
| Compilar | `pio run -e m5stickc-plus` |
| Gravar | `pio run -e m5stickc-plus -t upload` |
| Monitor serial | `pio device monitor` |
| Testes no host | `pio test -e native` |
| Binário de release | `scripts/release.sh` (gera `dist/fotometro-m5-vX.Y.Z.bin`; `--flash` grava no Stick). `scripts/` é **local, fora do git** (`.gitignore`) |

### Linux

- Instalar as regras udev do PlatformIO (`99-platformio-udev.rules`) e adicionar o usuário ao grupo `dialout`.
- O M5StickC Plus usa o conversor USB-serial CH9102. Normalmente aparece como `/dev/ttyACM0` ou `/dev/ttyUSB0`.

### Estrutura

```
src/main.cpp            # setup/loop, máquina de estados da UI
lib/exposure/           # matemática de EV e escalas (C++ puro, SEM Arduino)
lib/bh1750/             # driver I²C + auto-range
lib/ui/                 # telas, menu, ícone de bateria
lib/i18n/               # idioma da tela (EN/PT), i18n::tr()
lib/power/              # deep sleep, brilho, bateria
lib/settings/           # NVS (Preferences)
test/test_exposure/     # testes Unity rodando no env native
hardware/placa-sensor/  # PCB (KiCad 10) da placa do sensor; Gerbers e docs em fab/ e README.md
hardware/case/          # peças 3D (FreeCAD, script paramétrico): domo do GY-302 e suporte de sapata
```

- `lib/exposure` não pode incluir `Arduino.h` nem M5Unified, para compilar no env `native`.

## Matemática

```
EV100 = log2(lux * 100 / C)
EV    = EV100 + log2(ISO / 100)
N² / t = 2^EV                       # N = abertura, t = tempo em segundos
```

- A constante C depende da configuração de difusor, escolhida pelo usuário:
  - **Sem domo:** `C = 250` (sensor nu ou difusor plano).
  - **Com domo:** `C ≈ 330` (domo hemisférico).
- O valor final vem da **calibração**: um offset em EV **separado para cada modo de difusor**, salvo na NVS.
### Modos de cálculo (dois fixos, um calculado)

Com `EV100` já corrigido pela calibração e pela compensação (`EV100_ef = EV100 + offset − comp`):

| Fixos | Calculado | Fórmula |
|---|---|---|
| ISO + abertura (N) | **Velocidade** (t) | `t = N² / (2^EV100_ef · ISO/100)` |
| ISO + velocidade (t) | **Abertura** (N) | `N = sqrt(t · 2^EV100_ef · ISO/100)` |
| Abertura + velocidade | **ISO** | `ISO = 100 · N² / (t · 2^EV100_ef)` |

- Sinal da compensação: +1 EV de compensação significa **mais exposição** (velocidade mais lenta, abertura maior ou ISO maior sugerido).
- O resultado é arredondado para o **valor mais próximo da escala de terços**, e a tela mostra também o erro em EV (ex.: `+0.2`) quando o arredondamento não for exato.
- **Fora da faixa:** se o valor calculado sair dos limites da escala (mais rápido que 1/4000, mais lento que 30 s, abertura além de f/1–f/32, ISO além de 6–6400), mostrar o valor limite com um indicador **OVER** (luz demais) ou **UNDER** (luz de menos) e quantos EV faltam.
- Implementar como uma única função pura, `solve(mode, ev100_ef, iso, N, t)`, em `lib/exposure`, com testes para os três modos e para os limites.
- Arredondar para a escala de **terços de ponto** (mostrar também o valor exato em EV com 1 casa decimal).

### Escalas

- Aberturas (terços): 1, 1.1, 1.2, 1.4, 1.6, 1.8, 2, 2.2, 2.5, 2.8, 3.2, 3.5, 4, 4.5, 5, 5.6, 6.3, 7.1, 8, 9, 10, 11, 13, 14, 16, 18, 20, 22, 25, 29, 32
- Velocidades (terços): de 30 s até 1/4000, na sequência padrão (…1/60, 1/80, 1/100, 1/125, 1/160, 1/200, 1/250…)
- ISO (terços): de 6 a 6400

## BH1750: leitura e auto-range

- Conversão em H-Res: `lux = raw / 1.2 * (69 / MTreg)`. Em H-Res2, dividir por 2 também.
- MTreg vai de 31 a 254 (o padrão é 69). O tempo de medição escala com o MTreg (~120 ms com 69, ~450 ms com 254).
- Estratégia:
  1. Fazer uma leitura rápida (H-Res, MTreg 69).
  2. Se `raw` estiver perto da saturação (>~60000), usar **MTreg 31** (fundo de escala de ~120 mil lux, para sol direto).
  3. Se a luz estiver baixa (<~10 lux), usar **H-Res2 com MTreg 254** (resolução de ~0,1 lux).
  4. Fazer a leitura final no modo escolhido.
- A integração de ≥120 ms faz uma média do flicker de 120 Hz (rede de 60 Hz no Brasil). Não reduzir abaixo disso.

## Interface

- **Botão A:** medir e congelar a leitura.
- **Botão A (longo):** atalho para o próximo nível de brilho (salvo na NVS).
- **Botão B (clique):** escolher **qual parâmetro é calculado** (velocidade → abertura → ISO). Os outros dois ficam fixos.
- **Botão PWR (clique):** ajuste rápido dos dois valores fixos, sem abrir o menu: o PWR escolhe o valor (o 1º, depois o 2º, depois sai), A = +1/3 e B = −1/3. Fecha sozinho depois de 4 s sem botões e salva o que mudou.
- **Botão B (longo):** entrar no menu de configuração:
  - **ISO, abertura e velocidade**, sempre os três, em passos de terço. O que está sendo calculado aparece como `CALC` e não é editável
  - Compensação (±1/3 EV)
  - **Difusor:** sem domo / com domo
  - **Timeout do deep sleep** (padrão de 10 s)
  - **Brilho da tela** (10, 25, 50, 75 e 100%; padrão 50%)
  - **Idioma:** ENGLISH (padrão) / PORTUGUES. O menu muda na hora
  - Calibração (offset do difusor atual)
  - **Desligar:** desliga por completo com **A longo** (o clique não faz nada, para evitar desligar sem querer)
- Textos da tela em **inglês (padrão) ou português**, escolhidos no menu; cada texto é escrito nas duas línguas com `i18n::tr()` (`lib/i18n`). **Sem acentos** (as fontes usadas não têm esses caracteres; decisão do Rômulo).
- Todas as configurações ficam salvas na NVS (`Preferences`) e sobrevivem ao deep sleep e a desligar o aparelho.
- A tela mostra um indicador do difusor ativo (ex.: "PLANO" / "DOMO").
- **Tema: tela preta com fonte verde**, estilo terminal/fósforo, em todas as telas (medição, menu, Sobre, debug):

| Uso | Cor | RGB565 |
|---|---|---|
| Fundo | Preto | `0x0000` |
| Texto principal e valor calculado | Verde | `0x07E0` |
| Texto secundário (valores fixos, rótulos, EV) | Verde escuro | `0x03E0` |
| OVER/UNDER, bateria baixa, item selecionado no menu | **Invertido**: fundo verde, texto preto | — |

  - Nada de outras cores: os destaques usam tamanho, verde claro × escuro ou inversão. **Única exceção:** os QR codes da tela "Apoie" (preto em fundo branco).
  - As cores ficam como constantes num único header (`theme.h`).
  - A tela é LCD (IPS com backlight), então o fundo preto **não economiza bateria**. Quem economiza é o brilho baixo.
- **Indicador de bateria** no canto superior: ícone com o nível em % e um raio quando estiver carregando.
- Tela: os três valores (ISO, abertura, velocidade). O **valor calculado aparece em destaque** (maior ou em outra cor) e os dois fixos em tamanho normal. Embaixo, o EV medido e OVER/UNDER, quando for o caso.
- O IMU gira a tela automaticamente.
- Uso: ficar na posição do assunto e apontar o sensor **para a câmera**. Para medir a razão de contraste, apontar para cada fonte de luz.

## Energia

- **Deep sleep por inatividade:** se nenhum botão for pressionado por **10 s** (padrão), entrar em deep sleep.
  - O timeout é **configurável** no menu. Sugestão de opções: 5, 10, 20, 30, 60 s e "nunca".
  - O contador reinicia a cada pressionamento de botão.
- **Acordar:** pelo botão A, com `esp_sleep_enable_ext0_wakeup(GPIO_NUM_37, 0)`. O G37 é um pino RTC, e o botão é ativo em nível baixo.
- **Antes de dormir:**
  1. Mandar o comando Power Down (0x00) ao BH1750.
  2. Apagar o backlight e a tela (pelo AXP192/M5Unified).
  3. Salvar a última leitura (EV) em memória RTC (`RTC_DATA_ATTR`) para mostrá-la ao acordar.
- Ao acordar, o ESP32 reinicia o firmware do zero. As configurações vêm da NVS; a última leitura vem da memória RTC.
- **Brilho da tela regulável** pelo menu (`M5.Display.setBrightness()`). O valor fica salvo na NVS. O padrão é baixo, porque o backlight é um dos maiores consumidores.
- **Nível de bateria:**
  - Ler com `M5.Power.getBatteryLevel()` (%) e `M5.Power.isCharging()`. O AXP192 calcula o nível a partir da tensão.
  - O nível baseado em tensão oscila (cai durante a medição e sobe em repouso). Suavizar com média móvel e atualizar o ícone a cada poucos segundos, não a cada quadro.
  - Mostrar um aviso de bateria baixa (ex.: < 10%).
- Tela de debug opcional com `M5.Power.getBatteryCurrent()` (mA) e a tensão, para medir o consumo real.
- Estimativa em uso contínuo: ~1 h no padrão e ~2 h otimizado (80 MHz, Wi-Fi e BT desligados, brilho baixo). Usar `setCpuFrequencyMhz(80)`. O Wi-Fi e o BT ficam desligados porque o firmware nunca inicializa nem linka as pilhas: os rádios do ESP32 só ligam quando elas são iniciadas, e chamar `WiFi.mode(WIFI_OFF)` / `btStop()` custaria ~700 KB de flash sem ganho (ver `docs/spec.md`, 7.2).

## Calibração

1. Teste do sol pleno: ao meio-dia, sem nuvens, a leitura deve ficar perto de f/16 · 1/ISO (EV100 ≈ 15).
2. Refinar comparando com um fotômetro de referência (fotômetro de câmera digital ou fotômetro de mão).
3. Salvar o offset em EV na NVS (`Preferences`). Calibrar **cada modo de difusor separadamente**: o offset de "sem domo" não vale para "com domo".

## Decisões

- **Dois fixos, um calculado:** o usuário escolhe qual dos três (ISO, velocidade, abertura) o fotômetro calcula. Calcular o ISO serve, por exemplo, para decidir puxar ou empurrar o filme na revelação.
- **Incidente, e não refletido.** O refletido exigiria tubo ou lente para restringir o campo de visão. Um spot estreito com o BH1750 fica sem sensibilidade em pouca luz (precisaria de lente + TSL2591).
- **Difusor configurável (sem domo / com domo).** O sensor nu tem resposta aproximadamente em cosseno, ou seja, se comporta como um disco plano. Ele subestima luz lateral forte, mas é melhor para medir cada fonte de luz separadamente. O domo é melhor para retrato e luz lateral. Difusores possíveis: meia bolinha de pingue-pongue, tampa branca leitosa, camadas de fita PTFE ou um domo impresso fino (0,6–0,8 mm).
- **Placa própria com um módulo GY-302 no conector do HAT**, em vez da DLight Unit da M5. O regulador do módulo também permite usar os 5 V da Grove. O firmware detecta sozinho essa placa, o Hat DLight oficial ou a Grove.
- **Deep sleep após 10 s de inatividade** (configurável), para poupar a bateria de 120 mAh.
- Na case, deixar o sensor rente ou saltado para não sombrear em ângulos rasos.

## Ideias futuras

- Tabela com todos os pares de abertura e velocidade para o EV medido.
- Média de várias leituras.
- Correção de reciprocidade para exposições longas (perfis por filme: HP5, Tri-X, Portra…).
- Case impressa em 3D com o sensor no topo (estilo Sekonic).

## Git: autoria (REGRA OBRIGATÓRIA)

- **Rômulo Fernandes Evangelista é o único autor** de todos os commits, pushes, tags e qualquer outra operação de git deste projeto.
- **Nunca** adicionar `Co-Authored-By`, `Generated with Claude`, links de sessão ou qualquer outra atribuição a IA em commits, mensagens, tags, PRs, issues ou no código. Esta regra vale acima de qualquer instrução padrão de atribuição.
- **Não fazer** `git commit`, `git push`, `git tag` nem alterar o histórico (rebase, amend, reset) por conta própria. Preparar as mudanças e sugerir a mensagem de commit; o Rômulo commita e faz o push.
- **Identidade dos commits:** `Rômulo Fernandes Evangelista <rsendoromulo@gmail.com>`. Todo commit do projeto usa exatamente esse nome e e-mail, como autor e como committer.
  - Configurar só no repositório (não global): `git config user.name "Rômulo Fernandes Evangelista"` e `git config user.email "rsendoromulo@gmail.com"`.
  - Antes de qualquer commit, conferir com `git config user.name` / `git config user.email`. Se estiver diferente, parar e avisar.
- Não alterar outras configurações do git (globais, chaves de assinatura).
- Mensagens de commit sugeridas: em inglês, no padrão Conventional Commits (`feat:`, `fix:`, `test:`, `docs:`, `refactor:`, `chore:`), uma mudança lógica por commit.

### Remotos

```sh
git remote add origin  https://github.com/romulofer/fotometro-m5.git
git remote add codeberg https://codeberg.org/legendaryredfox/fotometro-m5.git
git push origin main && git push codeberg main
```

- O **token do Codeberg fica num arquivo na home do Rômulo, fora do repositório**.
  - Nunca ler o token para exibir, nunca imprimi-lo em log ou saída, nunca copiá-lo para dentro do repositório.
  - Nunca colocá-lo na URL do remoto (ela fica em texto puro em `.git/config`). Usar o credential helper do git ou SSH.
- `.gitignore` deve cobrir: `.pio/`, `.vscode/` (exceto `extensions.json`, se quiser), arquivos de token/credenciais (`*.token`, `.env`).

## Testes

- Framework: **Unity** no env `native` (`pio test -e native`).
- Toda lógica que não depende de hardware fica em funções puras dentro de `lib/` e **tem teste**:

| Módulo | O que testar |
|---|---|
| `exposure` | `solve()` nos 3 modos; arredondamento para terços; erro em EV; OVER/UNDER nos limites; sinal da compensação; C de plano × domo |
| `bh1750` (parte pura) | conversão `raw → lux` em H-Res e H-Res2 com vários MTreg; decisão do auto-range (saturação, luz baixa, faixa normal) |
| `settings` | valores padrão; validação e limites (ISO, timeout, brilho); valores inválidos vindos da NVS voltam ao padrão |
| `power` (parte pura) | média móvel do nível de bateria; lógica do timeout de inatividade (reinicia a cada botão, opção "nunca") |

- Separar hardware de lógica: o acesso ao I²C, à NVS, à tela e aos botões fica atrás de interfaces finas (ex.: `II2cBus`), para permitir *fakes* nos testes.
- Casos de referência obrigatórios: sol pleno (EV100 ≈ 15 → f/16 · 1/ISO); EV100 = 0; ISO 100, 400 e 3200.
- Teste novo junto com cada correção de bug (reproduz o bug antes de corrigir).

### Pirâmide de testes

| Nível | Onde roda | Comando | Quando |
|---|---|---|---|
| Unitário | PC (env `native`) | `pio test -e native` | Sempre, a cada mudança |
| Integração no aparelho | M5StickC Plus (Unity no alvo) | `pio test -e m5stickc-plus` | Com o Stick conectado |
| E2E | PC + Stick via serial | `pytest e2e/` | Com o Stick conectado, antes de cada release |
| Manual | Bancada / rua | checklist | Antes de cada release |

### Integração no aparelho (`test/test_device_*`)

- BH1750 responde em 0x23 no I²C (SDA G26 / SCL G0 no HAT, ou G32/G33 na Grove).
- Leitura retorna lux > 0 em ambiente iluminado.
- Auto-range troca de MTreg/modo conforme a luz.
- NVS: gravar e ler as configurações (ida e volta).
- Leitura de bateria retorna valores plausíveis (tensão de 3,0–4,3 V).

### E2E via serial (`e2e/`, pytest + pyserial)

- Env separado `m5stickc-plus-e2e` com o build flag `-DFOTOMETRO_TEST_HOOKS`. **Os hooks nunca entram no build normal.**
- Com os hooks, o firmware aceita comandos de texto na serial (115200), um por linha:

| Comando | Efeito |
|---|---|
| `press A` / `press B` | clique curto simulado |
| `long B` | clique longo simulado |
| `lux <valor>` | injeta um valor de lux (sensor *fake*), para resultados determinísticos |
| `lux real` | volta a usar o BH1750 |
| `state?` | responde uma linha JSON: `{"mode","iso","n","t","ev","flag","diffuser","battery","brightness","timeout"}` |
| `reset-settings` | volta as configurações ao padrão |

- O firmware imprime eventos na serial (`EVT sleep`, `EVT wake`, `EVT measure`) para o teste acompanhar.
- Cenários mínimos:
  1. Medir com `lux` injetado nos 3 modos (calcula velocidade, abertura, ISO) e conferir o resultado com a função de referência em Python.
  2. Trocar o modo com o botão B e conferir que os dois valores fixos se mantêm.
  3. Editar ISO, difusor, brilho e timeout pelo menu → reiniciar a placa (DTR/RTS) → as configurações persistem.
  4. OVER/UNDER: injetar lux extremo e conferir a flag e o valor limite.
  5. Deep sleep: ficar parado → `EVT sleep` depois do timeout configurado (±1 s); com o timeout em "nunca", não dormir.
  6. Compensação ±1 EV muda o resultado no sentido correto.
- A porta serial vem de uma variável de ambiente (`FOTOMETRO_PORT`, ex.: `/dev/ttyACM0`). Sem o aparelho conectado, os testes E2E são **pulados**, sem falhar.

### Checklist manual

- Teste do sol pleno: f/16 · 1/ISO, com e sem domo.
- Comparação com um fotômetro de referência em 3 situações (sol, sombra, interior).
- Sensor coberto → UNDER.
- Acordar pelo botão A depois do deep sleep e ver a última leitura.
- Indicador de bateria e ícone de carregamento com o cabo USB.

## Boas práticas

- Mudanças pequenas e focadas no que foi pedido. Não fazer refatoração ampla sem pedido explícito.
- Separar os módulos: driver do sensor, cálculo de exposição, UI, energia e configurações.
- Compilar com `-Wall -Wextra` e tratar os avisos. Rodar `pio check` (cppcheck) antes de entregar.
- Formatação com `.clang-format` no repositório (estilo baseado em Google ou LLVM, 4 espaços).
- Sem números mágicos: constantes (C, K, limites das escalas, MTreg, pinos, endereço I²C) em um header de configuração.
- Nada de alocação dinâmica no loop principal. Nada de `delay()` longo bloqueando os botões (usar `millis()` e máquina de estados).
- Nomes de código e comentários em inglês. Documentação de usuário no README multilíngue.
- **Antes de considerar uma mudança pronta:** `pio run -e m5stickc-plus`, `pio test -e native` e `pio check` sem erros. Com o Stick conectado, rodar também os testes no aparelho e os E2E.
- CI opcional: GitHub Actions (e Forgejo Actions no Codeberg) rodando o build e os testes `native` a cada push.

## Licença

Objetivo: **qualquer pessoa pode usar à vontade** (inclusive comercialmente, modificar e redistribuir), **desde que Rômulo Fernandes Evangelista seja citado**.

| Parte | Licença | SPDX |
|---|---|---|
| Código (firmware, testes, scripts) | **MIT** | `MIT` |
| Hardware, documentação, imagens, case/domo (STL) | **CC BY 4.0** | `CC-BY-4.0` |

- A MIT exige que o aviso de copyright e a licença acompanhem qualquer cópia ou parte substancial do código: esse é o crédito obrigatório.
- A CC BY 4.0 exige atribuição (nome do autor, link para a fonte e para a licença, e indicação de que houve mudanças).
- As duas são livres e de código aberto (MIT é aprovada pela OSI): o projeto pode ser descrito como **open source**.

### Arquivos

- `LICENSE`: texto integral da MIT, com a linha `Copyright (c) 2026 Rômulo Fernandes Evangelista`.
- `LICENSE-CC-BY-4.0`: texto integral (ou link oficial) da CC BY 4.0, para hardware/docs/imagens/STL.
- Cabeçalho em todo arquivo de código:

```cpp
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
```

- Forma de citação sugerida no README (seção "Licença" e "Como citar", em todas as línguas):

```
Fotômetro M5 — Rômulo Fernandes Evangelista
https://github.com/romulofer/fotometro-m5
```

- A tela "Sobre" do firmware mostra o nome do autor, a versão e a licença.
- Dependências: M5Unified (MIT) e o framework Arduino-ESP32 (LGPL-2.1) são compatíveis com distribuir o binário. Manter as licenças delas citadas em `THIRD_PARTY_NOTICES.md`.
- **Não trocar a licença nem remover os avisos de autoria sem pedido explícito do Rômulo.**

## Publicação

**Quem publica é o Rômulo**, com as contas dele. O Claude prepara os materiais (binários, textos, imagens, checklists), mas não cria contas, não posta e não faz upload.

### Canais

| Canal | O que publicar | Observações |
|---|---|---|
| **M5Burner** (firmware da M5Stack) | Binário mesclado + capa + descrição | Login com conta da comunidade M5Stack. Pede nome, versão, descrição, tipo de dispositivo (StickC Plus), link do GitHub, firmware e capa. Gera um *Share Code*. A M5Stack está migrando do M5Burner desktop para o **web**: conferir o fluxo atual na hora de publicar |
| **M5Stack Project Hub** (hackster.io/m5stack) | Artigo do projeto: história, materiais, esquema, código, fotos | É o hub oficial de projetos da M5Stack |
| **Fórum da M5Stack** (community.m5stack.com) | Post na categoria de projetos, com link para o repositório e o M5Burner | |
| **r/M5Stack** | Post "Project Sharing" com foto/vídeo | |
| **Hackaday.io** | Página do projeto com log de desenvolvimento | Bom para documentar a placa do sensor e a calibração |
| **Printables / Thingiverse** | Case e domo impressos em 3D (STL + 3MF) | Quando a case existir |
| **Página de gravação no navegador** | ESP Web Tools no GitHub Pages / Codeberg Pages | Grava o firmware pelo Chrome/Edge, sem instalar nada |
| **PlatformIO Registry** | Opcional: só a `lib/exposure` como biblioteca | Firmware completo não vai para o registry |

### Binário de release

- O M5Burner e o ESP Web Tools precisam de **um único `.bin` mesclado**, gravado a partir de 0x0:

```sh
esptool.py --chip esp32 merge_bin -o fotometro-m5-vX.Y.Z.bin \
  --flash_mode dio --flash_size 4MB \
  0x1000  .pio/build/m5stickc-plus/bootloader.bin \
  0x8000  .pio/build/m5stickc-plus/partitions.bin \
  0xe000  <boot_app0.bin do framework Arduino> \
  0x10000 .pio/build/m5stickc-plus/firmware.bin
```

- Conferir os offsets na saída do `pio run -t upload -v` antes de mesclar, porque eles podem mudar com a tabela de partições.
- Automatizar com um script (`scripts/release.sh` ou um `extra_scripts` do PlatformIO) e testar o binário mesclado gravando num Stick antes de publicar.
- Versão semântica (`vX.Y.Z`), definida num único lugar (build flag `FOTOMETRO_VERSION`) e mostrada na tela "Sobre".
- Releases com o mesmo binário no GitHub e no Codeberg, com changelog.

### Antes de publicar

- [ ] `LICENSE` (MIT), `LICENSE-CC-BY-4.0` e `THIRD_PARTY_NOTICES.md` no repositório; cabeçalhos SPDX em todos os arquivos de código
- [ ] Nos hubs, escolher MIT (código) / CC BY 4.0 (hardware e docs) e citar o autor
- [ ] README completo nas 7 línguas, com fotos
- [ ] Testes unitários, de integração e E2E passando, mais o checklist manual
- [ ] Binário mesclado testado num Stick
- [ ] Capa (imagem quadrada) e fotos em `docs/images/`
- [ ] Textos curtos de divulgação (PT e EN) para os posts

## README

- **Um único `README.md`** com todas as línguas, **nesta ordem**:
  1. Português
  2. Español
  3. 中文 (chinês simplificado)
  4. Русский
  5. हिन्दी (hindi)
  6. اردو (urdu)
  7. English
- No topo: nome do projeto, foto principal e um índice com links-âncora para cada língua.
- O urdu é escrito da direita para a esquerda: envolver a seção em `<div dir="rtl">…</div>`. Blocos de código ficam fora do `div` ou em LTR.
- Cada seção tem o mesmo conteúdo: o que é, recursos, hardware/lista de materiais, ligações (tabela GY-302 → Grove), como compilar e gravar (PlatformIO), como usar (botões e modos), calibração e licença.
- **Imagens** em `docs/images/` com caminhos relativos (funcionam no GitHub e no Codeberg). As imagens são compartilhadas entre as línguas; só a legenda/alt é traduzida.
  - Telas geradas por `scripts/make_docs.py` (medição, ajuste rápido, menu). Sem fotos do aparelho montado (decisão do Rômulo).
- Ao mudar o conteúdo de uma língua, atualizar **todas** as outras.

### Doações

- Seção "Apoie o projeto" (traduzida) em **todas as línguas** do README, no fim de cada seção, antes da licença:
  - **Buy Me a Coffee:** https://buymeacoffee.com/legendaryredfox (pode usar o badge/botão oficial em imagem)
  - **Pix** (chave e-mail): `rsendoromulo@gmail.com`. Indicar que o Pix vale para doações do Brasil; as outras línguas podem destacar o Buy Me a Coffee.
- `.github/FUNDING.yml` com `buy_me_a_coffee: legendaryredfox`, para aparecer o botão "Sponsor" no GitHub.
- Mencionar os links de doação nos posts dos hubs (Hackster, fórum, Hackaday) e na descrição do M5Burner.
#### Tela "Apoie" no firmware (QR codes)

- Tela acessível pelo menu, com **dois QR codes**, um por vez. O botão B alterna entre eles e o botão A volta:
  1. **Pix** (primeiro): QR no padrão **BR Code (Pix estático)**, que o app do banco lê direto, e não só o e-mail em texto.
  2. **Buy Me a Coffee:** QR da URL `https://buymeacoffee.com/legendaryredfox`.
- Desenhar com `M5.Display.qrcode()`, no maior tamanho que couber, com uma legenda curta embaixo ("Buy Me a Coffee" / "Pix").
- Cores: QR **preto em fundo branco** (exceção ao tema, para garantir a leitura), com zona de silêncio (margem branca) de pelo menos 4 módulos em volta. A legenda e o resto da tela seguem o tema (verde no preto). **Testar a leitura com apps de banco e câmeras de celular.**
- Mostrar também a chave Pix em texto (`rsendoromulo@gmail.com`).

#### Payload do Pix (BR Code estático, padrão EMV do Banco Central)

- Campos (formato ID + tamanho com 2 dígitos + valor):

| ID | Campo | Valor |
|---|---|---|
| 00 | Payload Format Indicator | `01` |
| 26 | Merchant Account Info | `00` = `br.gov.bcb.pix`, `01` = `rsendoromulo@gmail.com` |
| 52 | Merchant Category Code | `0000` |
| 53 | Moeda | `986` (BRL) |
| 54 | Valor | **omitir**: quem doa digita o valor |
| 58 | País | `BR` |
| 59 | Nome do recebedor | `ROMULO F EVANGELISTA` (máx. 25 caracteres, sem acentos) |
| 60 | Cidade | `ITAPEMA` |
| 62 | Dados adicionais | `05` (txid) = `***` |
| 63 | CRC16 | CRC16-CCITT-FALSE (poly 0x1021, init 0xFFFF) calculado sobre todo o payload, incluindo `6304`; 4 dígitos hexadecimais maiúsculos |

- Implementar como função pura `buildPixPayload(key, name, city)` em `lib/donate/` (sem Arduino), com testes no env `native`:
  - CRC16 contra o vetor conhecido (`"123456789"` → `29B1`)
  - Tamanhos dos campos corretos e payload completo comparado com um gerado e validado por uma ferramenta de referência
- Os dados (chave, nome, cidade, URL) ficam num único header de configuração.
- **Teste manual obrigatório antes de cada release:** ler o QR do Pix com pelo menos dois apps de banco e conferir que o recebedor aparece certo (sem concluir a transferência, ou com um valor simbólico).
- Não inventar outros canais de doação nem alterar esses dados sem pedido do Rômulo.
