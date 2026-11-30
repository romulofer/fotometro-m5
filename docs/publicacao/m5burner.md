# Publicação no M5Burner — v0.8.9

Material pronto para o formulário **USER CUSTOM → Publish** do M5Burner
(login com a conta da comunidade M5Stack). Confira o fluxo atual na hora:
a M5Stack está levando o M5Burner para a versão web.

## Arquivos

| Campo | Arquivo |
|---|---|
| FirmWare | `dist/fotometro-m5-v0.8.9.bin` (gerar com `scripts/release.sh`, local, fora do git; 629264 bytes, gravado a partir de 0x0) |
| SHA-256 | `e588cbff455c0c92d67e5475c394a62ef7ae9cf9633a57c5f11768945260527b` |
| Cover | `docs/images/capa.png` (512 × 512) |

## Campos

| Campo | Valor |
|---|---|
| Name | `Fotometro M5` |
| Version | `v0.8.9` |
| Device Type | `StickC Plus` |
| Github | `https://github.com/romulofer/fotometro-m5` |

### Description (inglês, para o público do M5Burner)

```
Incident-light meter for film photography. M5StickC Plus + BH1750 light sensor
(GY-302 board on the HAT header, the official Hat DLight, or a Grove BH1750:
detected automatically).

Fix two of ISO, aperture and shutter speed; the meter calculates the third,
rounded to 1/3 stops, with the EV and OVER/UNDER warnings. Flat or dome
diffuser with separate calibration, deep sleep after 10 s (wake with button A),
battery indicator. Screen in English or Portuguese.

Buttons: A = measure, B = choose what is calculated, PWR = quick edit,
long B = menu. Manual and source: github.com/romulofer/fotometro-m5

MIT (code) / CC BY 4.0 (hardware, docs). Author: Romulo Fernandes Evangelista.
Support: buymeacoffee.com/legendaryredfox
```

### Descrição (português, se houver espaço ou para o post do fórum)

```
Fotômetro de luz incidente para fotografia analógica. M5StickC Plus + sensor
BH1750 (placa GY-302 no conector do HAT, Hat DLight oficial ou BH1750 na Grove:
detectado sozinho).

Fixe dois entre ISO, abertura e velocidade; o fotômetro calcula o terceiro,
em terços de ponto, com o EV e avisos OVER/UNDER. Difusor plano ou domo com
calibração separada, deep sleep após 10 s (acorda no botão A), indicador de
bateria. Tela em inglês ou português (menu LANGUAGE).

Manual e código: github.com/romulofer/fotometro-m5
MIT (código) / CC BY 4.0 (hardware e docs). Autor: Rômulo Fernandes Evangelista.
Apoie: buymeacoffee.com/legendaryredfox · Pix: rsendoromulo@gmail.com
```

## Depois do upload

- [ ] Gravar pelo próprio M5Burner num Stick (Burn) e conferir o boot.
- [ ] **Publish** para deixar público e anotar o **Share Code**.
- [ ] Colocar o Share Code no README (7 línguas) e no release do GitHub.
