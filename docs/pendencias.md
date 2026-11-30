# Pendências da revisão de código (2026-11-30)

Revisão do projeto inteiro. Cada correção de bug vem com um teste que reproduz o problema antes do fix.

## Importantes

- [x] **Troca de sensor no meio da medição trava em Measuring** (`src/main.cpp:125`, build E2E).
  `lux <v>` / `lux real` trocam `activeSensor` com uma medição pendente; o sensor novo só devolve Idle, então `onMeasureDone`/`onMeasureError` nunca roda. Depois disso o A não responde e o aparelho não dorme.
  Fix: se `measureState() == Measuring`, reiniciar a medição no sensor novo, chamar `onMeasureError()` ou recusar com `ERR busy`.
- [x] **Timeout durante a edição no menu perde a edição** (`src/main.cpp:296`).
  O aparelho dorme sem salvar. Brilho e timeout já foram aplicados como prévia e ficam diferentes da NVS; ISO, abertura, compensação e calibração se perdem sem aviso.
  Fix: antes de `goToSleep()`, se `appState->editing()`, confirmar e salvar (ou voltar a `beforeEdit_`). Avaliar pausar o timer durante a edição.

## Menores

- [x] **Resultado antigo continua na tela depois de erro do sensor** (`lib/app/app.cpp:59`).
  `onMeasureError()` mantém `lux_`, então `solution()` ainda devolve o resultado anterior ao lado de "SEM SENSOR". Fix: limpar `lux_` e `saturated_` no erro, ou esconder o resultado em NoSensor.
- [x] **`reset-settings` pode não redesenhar** (`src/main.cpp:139`).
  O `App` novo começa com `revision()` 0; se `lastRevision` também for 0, `redrawIfNeeded` pula. Fix: `lastRevision = UINT32_MAX` depois do reset.
- [x] **Eixo do IMU da rotação está inconsistente** (`lib/app/rotation.h:4`, `lib/config/config.h`, `src/main.cpp:82`).
  Os comentários dizem eixo longo; o código passa `ax` e diz eixo curto (X). Conferir no aparelho qual eixo leva a gravidade em paisagem e corrigir o código ou os comentários.
  Feito: comentários alinhados com o código (eixo curto X).
- [x] **Conferir no aparelho** que a tela gira em paisagem ao virar 180°: ok (eixo X confirmado).
- [x] **Debug mostra "SEM LEITURA" depois de acordar** (`src/main.cpp:271`).
  A restauração da RTC não preenche `hasReading` / `lastReading`. Fix: preencher os dois ao restaurar.
- [x] **Teste do auto-range no aparelho é instável perto do limiar** (`test/test_device_bh1750/test_device_bh1750.cpp:74`).
  O MTreg 31 é escolhido com raw da sondagem > 60000 (~50 klx), mas a leitura final pode dar um pouco abaixo de 50000 lx. Fix: afrouxar para `r.lux > 40000.0f`.
- [x] **Legenda do QR ao lado, e não embaixo** (`lib/ui/ui.cpp:207`).
  O CLAUDE.md pede a legenda embaixo. Mover a legenda ou registrar o desvio no `docs/spec.md` e no CLAUDE.md.
  Feito: QR de 112 px (3 px por módulo + margem de 4 módulos) com a legenda embaixo.
- [x] **Wi-Fi/BT não são desligados explicitamente** (`src/main.cpp:229`).
  O `docs/spec.md` registra isso como decisão, mas o CLAUDE.md exige o desligamento explícito. Alinhar a regra (CLAUDE.md + AGENTS.md) ou adicionar o desligamento.
  Feito: regra do CLAUDE.md alinhada com a decisão (o AGENTS.md não tinha essa regra).
- [x] **Número mágico em `M5.Display.setRotation(1)`** (`src/main.cpp:258`).
  Usar `config::kRotationLandscapeA`.

## Revisão de UX/UI (2026-11-30)

- [x] Brilho cai para 1/4 nos 2 s antes do deep sleep; qualquer botão restaura.
- [x] Leitura restaurada depois do deep sleep: valor em verde escuro e `MEM` até a próxima medição.
- [x] `SAT` invertido (como OVER/UNDER).
- [x] Rótulo `CALC` + parâmetro (`VELOC` / `ABERT`) ao lado do valor calculado (no modo ISO o valor já diz "ISO").
- [x] Unidades: `+0.2 EV` e `COMP +1/3`.
- [x] Calibração com o difusor no rótulo: `CALIB PLANO` / `CALIB DOMO`.
- [x] Menu: posição (`MENU 4/12`), dicas dos botões e item `SAIR` no fim.
- [x] Valor em edição entre `< >`.
- [x] Dicas e textos pequenos (Font0) trocados por Font2 nas telas Apoie, Sobre e Debug.
- [x] Atalho de brilho: A longo na tela de medição. Os níveis continuam 10/25/50/75/100% (decisão 13.7 da spec).
- [x] Valor calculado em verde escuro durante a medição.
- [x] Acentos nos rótulos: decidido ficar sem. As fontes da M5GFX com acentos (efont) trazem milhares de glifos CJK (fontes de 17–25 MB) e mudariam o layout de todas as telas.
- [x] QR do Pix (BR Code estático, `lib/donate`) como primeira página da tela Apoie. Falta ler com dois apps de banco (T16 do roteiro).

## Bateria (2026-12-01)

- [x] IMU (MPU6886) não dormia no deep sleep: alguns mA a noite toda. Agora `M5.Imu.sleep()` antes de dormir (teste `test_imu_sleeps_and_wakes`).
- [x] Coulômetro do AXP192 na tela Debug: `SONO … mA … h` (média do último deep sleep, para sonos ≥ 10 min) e `DESC … mAh` (descarregado desde a última carga; o contador zera enquanto carrega). Parte pura em `lib/power/coulomb` (teste `test_coulomb`), leitura dos registradores em `src/main.cpp`, teste no aparelho `test_coulomb_counter_enable_and_clear`. Falta anotar o valor real de uma noite (T22 do roteiro).
- [x] Item de menu DESLIGAR (12/13, A longo; o clique não faz nada). Conferido no Stick: com o USB ligado, ele desliga e não volta sozinho.
- [x] `docs/manual-de-uso.pdf` e `docs/roteiro-de-teste.pdf` regenerados: menu de 12 itens, ajuste rápido pelo PWR, sensor no conector do HAT (seção 11 do manual) e roteiro com medições reais (T1–T22).
- [x] `docs/montagem-protoboard.pdf` continua sendo o guia da porta Grove, agora com um aviso: o firmware detecta o sensor na Grove sozinho. A montagem no HAT está no manual.

## Validação

- `pio test -e native`: 148 ok. Build dos dois envs sem avisos. `pio check`: nenhum defeito novo (o medium em `test/test_device_power/test_device_power.cpp:18` já existia).
- No Stick (sem o BH1750): `pio test -e m5stickc-plus` 13 ok, 4 pulados (sem sensor); `pytest e2e/` 20 ok, 1 pulado (`test_sensor_swap_during_measurement_restarts_it` precisa do BH1750). O `test_sleep_during_edit_keeps_the_edit` passou.
- [x] Conferido a olho no Stick: telas, rotação e aviso de brilho ok; QR do Pix lido pelos apps de banco.
- [x] Na rua: teste do sol pleno e comparação com um fotômetro de referência ok.
- `pio check`: nenhum defeito (o medium antigo de `test_device_power.cpp` e o low de `handleButton` foram corrigidos).
- CI: decidido não fazer.
- [x] Com o sensor ligado (placa soldada no conector do HAT, SDA G26, SCL G0, ADDR no GND): `pio test -e m5stickc-plus` 19 ok, nenhum pulado; `pytest e2e/` 22 ok.
- O GY-302 usado tem pull-ups de 4,7 kΩ na placa (resistores `472`, ligados ao 3,3 V do regulador do módulo) e 1 kΩ (`102`) no ADDR. Com o ADDR solto, ele respondeu em 0x5C; aterrado, em 0x23.

## Publicação (2026-11-30)

- [x] `README.md` nas 7 línguas (pt, es, zh, ru, hi, ur, en), com as telas em `docs/images/` (SVG gerado pelo `scripts/make_docs.py`).
- [x] `.github/FUNDING.yml` (Buy Me a Coffee).
- [x] `scripts/release.sh`: binário mesclado em `dist/` (ignorado pelo git) com o SHA-256.
- [x] Gravar o binário mesclado num Stick e conferir que ele dá boot (`scripts/release.sh --flash`). Conferido em 2026-11-30: `Fotometro M5 v0.1.0`, `EVT sensor sda=26 scl=0`, `EVT boot`.
- [x] Capa quadrada para o M5Burner: `docs/images/capa.png` (512×512, a partir da tela de medição).
- Decidido: sem textos de divulgação e sem fotos do aparelho montado. O firmware detecta os pinos sozinho: placa com o GY-302 (SDA G26, SCL G0), **Hat DLight** oficial (SDA G0, SCL G26) ou Grove (G32/G33). Custo medido: < 100 ms no boot no pior caso, 0 em uso normal.
