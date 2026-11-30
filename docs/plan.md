# Fotômetro M5 — Plano de desenvolvimento

Base: `docs/spec.md`. Cada fase termina com `pio run -e m5stickc-plus`, `pio test -e native` e `pio check` limpos, e com uma sugestão de commit (Conventional Commits). Quem commita é o Rômulo.

Ordem pensada para o sensor chegar depois: tudo que não precisa do BH1750 vem antes. O hardware real entra na fase 10.

Legenda de validação: **N** = testes native, **D** = gravado e conferido no Stick, **E** = E2E pela serial.

## Fase 0 — Esqueleto do repositório

- `.gitignore`, `.clang-format`, `LICENSE` (MIT), `LICENSE-CC-BY-4.0`, `THIRD_PARTY_NOTICES.md`, `AGENTS.md`.
- `platformio.ini` com os envs `m5stickc-plus`, `m5stickc-plus-e2e`, `native`; `-Wall -Wextra`; `FOTOMETRO_VERSION`.
- `lib/config/config.h` e `lib/config/theme.h`.
- `src/main.cpp` mínimo: tela preta, "Fotômetro M5" em verde, versão.
- Validação: **D** (build, upload em `/dev/ttyUSB0`, tela acende), `pio test -e native` com um teste trivial.
- Commit: `chore: project skeleton with PlatformIO envs and licenses`.

## Fase 1 — `lib/exposure`

- Escalas por índice (abertura, velocidade, ISO), rótulos, conversões.
- `ev100FromLux()`, `solve()`, arredondamento, OVER/UNDER, `outOfRangeEv`.
- Formatação para a tela (`"1/250"`, `"2.5\""`, `"f/5.6"`, `"+0.2"`, `"EV100 12.3"`), em buffers fixos.
- Testes: todos os casos da spec 3.6, contagem e monotonicidade das escalas, empate no arredondamento.
- Validação: **N**.
- Commits: `feat(exposure): third-stop scales`, `feat(exposure): solve() for the three modes`.

## Fase 2 — `lib/settings`

- `Settings`, `defaults()`, `validate()`, `IKeyValueStore`, loja fake, loja `Preferences`.
- Testes: padrões, cada campo inválido volta ao padrão sozinho, ida e volta pela loja fake, `schemaVersion`.
- Validação: **N**.

## Fase 3 — `lib/power` (parte pura)

- `InactivityTimer` (com "nunca" e overflow de `millis()`), `BatterySmoother`.
- Validação: **N**.

## Fase 4 — `lib/bh1750`

- Conversão `raw → lux`, decisão do auto-range, driver não bloqueante sobre `II2cBus`.
- Fake de I²C nos testes: sequência de bytes enviada, tempos de espera, NACK → erro.
- `ILightSensor` com duas implementações: BH1750 e fixo (para hooks de teste).
- Validação: **N**. No Stick sem sensor: scan I²C mostra "SEM SENSOR" (**D**).

## Fase 5 — `lib/app` + `lib/ui` + `src/main.cpp`

- Máquina de estados pura: telas (medição, menu, edição, Apoie, Sobre, Debug), eventos de botão, troca de modo, aplicação das configurações.
- Desenho com M5Unified: tela de medição, menu, ícone de bateria, tema.
- Testes de `lib/app`: sequências de eventos → estado esperado (troca de modo, edição de itens, limites, saída do menu salva).
- Validação: **N** + **D** (navegação real com os botões, sem sensor).

## Fase 6 — Energia no aparelho

- 80 MHz, Wi-Fi/BT desligados, brilho da NVS.
- Deep sleep com o timer de inatividade, `RTC_DATA_ATTR`, corte dos 5 V da Grove, wake por G37.
- Rotação pelo IMU.
- Validação: **D** (dormir, acordar com A, última leitura volta; corrente na tela Debug antes/depois das otimizações).

## Fase 7 — Hooks de teste e E2E

- `FOTOMETRO_TEST_HOOKS`: parser de comandos na serial, `state?` em JSON, eventos `EVT`.
- `e2e/` com pytest: `conftest.py` (porta via `FOTOMETRO_PORT`, pula sem aparelho, reset por DTR/RTS), referência Python da matemática, os 6 cenários do `CLAUDE.md`.
- Validação: **E** (roda sem o sensor, usando `lux <valor>`).

## Fase 8 — Testes no aparelho

- `test/test_device_nvs`, `test/test_device_power` (bateria, AXP192, corte dos 5 V), `test/test_device_bh1750` (este com `TEST_IGNORE` sem ACK em 0x23).
- Validação: `pio test -e m5stickc-plus`.

## Fase 9 — Doações, Sobre e Debug

- `lib/donate`: CRC16 e `buildPixPayload()` com testes; comparar com um payload de ferramenta de referência.
- Telas Apoie (dois QR), Sobre e Debug.
- Validação: **N** + **D**; leitura dos QR com câmera e com **dois apps de banco** (manual, feito pelo Rômulo).

## Fase 10 — Hardware real (protoboard)

- Montar o GY-302 na protoboard: VCC 5 V, GND, SDA G32, SCL G33, ADDR no GND.
- Antes de ligar: medir os pull-ups com multímetro.
- Scan I²C, leitura de lux, auto-range em escuro / interior / sol; rodar `test_device_bh1750`.
- Depois, migrar para a placa perfurada.
- Calibração inicial (teste do sol pleno, comparação com fotômetro de referência) e gravação dos offsets.

## Fase 11 — Documentação

- `README.md` nas 7 línguas (ordem do `CLAUDE.md`, urdu em RTL), "Apoie o projeto", "Licença", "Como citar".
- `.github/FUNDING.yml`; imagens em `docs/images/` (fotos ficam com o Rômulo).

## Fase 12 — Release

- `scripts/release.sh` (binário mesclado), página ESP Web Tools em `web/`, CI (GitHub Actions + Forgejo Actions).
- Gravar o binário mesclado num Stick e conferir.
- Textos de divulgação (PT/EN) e checklist "Antes de publicar". A publicação é do Rômulo.

## Riscos

| Risco | Mitigação |
|---|---|
| Sensor ainda não existe | Fases 0–9 não dependem dele; lux injetado no E2E |
| 2 botões tornam o menu lento | PWR como "−" (questão 1 da spec) |
| QR do Pix ilegível em 135 px | Testar cedo na fase 9; ECC baixo e versão mínima |
| Deep sleep com consumo alto (Grove 5 V ligada) | Cortar EXTEN do AXP192 antes de dormir; medir na tela Debug |
| Nível de bateria do AXP192 instável | Média móvel e atualização lenta |
