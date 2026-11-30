# Placa do sensor — Fotômetro M5

Placa portadora para o módulo **GY-302 (BH1750)** no **conector do HAT** do
M5StickC Plus. Ela tem só componentes de furo passante e é soldada à mão. É o
mesmo circuito da placa feita à mão que o firmware usa por padrão (SDA no G26,
SCL no G0), e o firmware detecta o sensor sozinho.

| Frente (lado da tela) | Verso (lado do GY-302) |
|---|---|
| ![Frente](fab/placa-top.png) | ![Verso](fab/placa-bottom.png) |

- Tamanho: **24 × 29,5 mm**, 2 camadas, 1,6 mm.
- Versão da placa: **v1.0** (no silk).
- Projeto KiCad 10: `placa-sensor.kicad_pro`, `.kicad_sch` e `.kicad_pcb`.

## Pinagem

**J1: conector do HAT** (barra de 8 pinos 90°). Pino 1 = quadrado, à direita
olhando a frente:

| Pino J1 | HAT do Stick | Ligado a |
|---|---|---|
| 1 | GND | GY-302 GND e ADDR |
| 2 | 5V (saída) | — |
| 3 | G26 | GY-302 **SDA** |
| 4 | G36/G25 | — |
| 5 | G0 | GY-302 **SCL** (e R1) |
| 6 | BAT | — |
| 7 | 3V3 | GY-302 **VCC** (e R1) |
| 8 | 5V (entrada) | — |

**J2: módulo GY-302** (5 furos, pino 1 quadrado):

| Pino J2 | GY-302 | Ligado a |
|---|---|---|
| 1 | VCC | 3V3 |
| 2 | GND | GND |
| 3 | SCL | G0 |
| 4 | SDA | G26 |
| 5 | ADDR | GND (endereço **0x23**) |

**R1** (4,7 kΩ, **opcional**): pull-up extra do G0 para o 3V3. O GY-302 já tem
4,7 kΩ no SDA e no SCL, então a placa funciona sem ele.

Por que o SCL vai no G0: o G0 define o modo de boot do ESP32 (nível baixo no
reset = modo de gravação). Só o ESP32 controla o SCL; um BH1750 travado no meio
de uma transferência pode segurar o SDA, mas nunca o SCL. Por isso o sensor é
alimentado pelo 3V3, nunca pelo 5V.

## Lista de materiais

| Ref. | Peça | Qtd. | Observação |
|---|---|---|---|
| PCB | Esta placa | 1 | Gerbers em `fab/` |
| J1 | Barra de pinos macho **90°**, 1×8, passo 2,54 mm | 1 | Encaixa no conector do HAT |
| J2 | Barra de pinos macho reta, 1×5, passo 2,54 mm | 1 | Normalmente vem com o GY-302 |
| U1 | Módulo **GY-302** (BH1750FVI) | 1 | Com os pull-ups `472` |
| R1 | Resistor 4,7 kΩ 1/4 W (axial, passo 7,62 mm) | 0–1 | Opcional |

## Como encomendar

Arquivo para o fabricante: **`fab/placa-sensor-gerbers-v1.0.zip`**: Gerbers
(cobre, máscara, silk e contorno, frente e verso) e furação Excellon (PTH e
NPTH). Funciona na JLCPCB, PCBWay, Aisler, OSH Park etc. Escolha:

| Opção | Valor |
|---|---|
| Camadas | 2 |
| Espessura | 1,6 mm |
| Tamanho | 24 × 29,5 mm (o site lê dos Gerbers) |
| Cobre | 1 oz |
| Acabamento | HASL sem chumbo (ou ENIG) |
| Cor | qualquer |
| Furo mínimo | 0,8 mm (sem vias) |
| Trilha/espaço mínimos | 0,4 mm / bem acima de 0,2 mm |
| Montagem (PCBA) | não precisa: só furo passante |

Na JLCPCB, a opção *Remove Mark* evita que o número do pedido seja impresso
no silk (confira o preço na hora do pedido).

Outros arquivos em `fab/`:

- `esquematico.pdf`: esquemático.
- `placa.pdf`: cobre e silk, camada por camada.
- `placa-sensor.step`: modelo 3D (para desenhar uma case).
- `placa-top.png`, `placa-bottom.png`: renderizações.
- `gerbers/`: os mesmos arquivos do zip, soltos.

## Montagem

1. **Antes de soldar**, encaixe a barra de 90° (J1) no conector do HAT do
   Stick e confira a orientação: o **GND da placa** (pino quadrado) tem que
   coincidir com o **GND marcado no Stick**. A face da placa com o texto
   "FOTOMETRO M5" fica para o **lado da tela**.
2. Solde o **J1** na frente, com o corpo plástico na borda de baixo e os pinos
   saindo para fora da placa.
3. (Opcional) Solde o **R1** na frente.
4. Solde a barra reta no GY-302 e depois o módulo no **verso** ("GY-302
   AQUI"), com o **sensor virado para fora**, para o lado oposto à tela. O VCC
   do módulo vai no furo quadrado do J2. O módulo cobre o verso da placa,
   para cima.
5. Corte o excesso dos terminais rente à placa, para o módulo assentar.
6. Confira com o multímetro, sem o Stick: não pode haver curto entre 3V3 e
   GND, nem entre SDA e SCL (entre eles deve medir cerca de 9 kΩ por causa dos
   pull-ups).
7. Encaixe no Stick e ligue. Na serial deve aparecer
   `EVT sensor sda=26 scl=0`, e a tela de medição não mostra `NO SENSOR`.

Se, com a placa encaixada, o lado do texto ficar virado para as costas do
Stick, solde o GY-302 na **frente**: os furos atravessam a placa e a ordem dos
pinos não muda (o módulo tem uma fileira só). O que importa é o sensor ficar
para fora, do lado oposto à tela. Nesse caso, deixe o R1 de fora ou solde-o no
verso.

## Licença

Hardware (esquemático, placa, Gerbers, imagens): **CC BY 4.0**.
Fotômetro M5 — Rômulo Fernandes Evangelista —
https://github.com/romulofer/fotometro-m5
