# Peças impressas — Fotômetro M5

Duas peças para imprimir em 3D:

| Peça | Arquivo | Para quê |
|---|---|---|
| **Suporte para sapata** | `suporte-sapata` | Prende o M5StickC Plus deitado (tela na horizontal) na sapata fria (*cold shoe*) da câmera |
| **Domo difusor** | `domo-gy302-13_9` ou `domo-gy302-13_5` | Domo encaixável sobre o módulo GY-302, para o modo **COM DOMO** |

Cada peça vem em `stl/`, `3mf/` e `step/` (o STEP serve para editar em
qualquer CAD).

## Suporte para sapata

![Suporte com o Stick](img/suporte-com-stick.jpg)

*O Stick na imagem é só ilustrativo (um bloco com as medidas dele).*

| Lado da tela | Lado da cena |
|---|---|
| ![Suporte, lado da tela](img/suporte-frente.jpg) | ![Suporte, lado da cena](img/suporte-tras.jpg) |

- O Stick entra pela frente, com a tela para fora: encaixe uma borda comprida
  debaixo das abas de baixo e empurre a outra até ela passar pelas abas de
  cima.
- Ele aceita o Stick nos dois sentidos (placa do sensor para a esquerda ou
  para a direita). A tela gira sozinha.
- As janelas nas paredes de cima e de baixo deixam livres o **botão B** e o
  **botão de ligar**. O Stick fica 12 mm acima da sapata, o que deixa espaço
  para apertar com o dedo o botão que ficar embaixo.
- A placa do sensor fica livre, para fora da ponta do suporte.
- Medidas: 48,5 × 17,6 × 44,3 mm; cerca de 8 cm³ de material.

**Para onde o sensor aponta.** O sensor fica no lado oposto ao da tela.

- **Tela para você:** o sensor aponta para a cena e mede a luz que vem dela.
  Funciona como um fotômetro de luz refletida de ângulo bem aberto, não como
  um incidente.
- **Suporte girado 180° na sapata** (a sapata aceita nos dois sentidos):
  - o sensor aponta para trás, para você, que é a direção certa para medir luz
    incidente da posição da câmera quando o assunto está na mesma luz;
  - a tela fica virada para a frente.

Em qualquer dos dois casos, a calibração do sol pleno vale para o difusor que
estiver em uso.

### Impressão

| Opção | Valor |
|---|---|
| Material | PLA ou PETG |
| Posição | Deitado sobre a parede de trás (já vem assim no arquivo) |
| Suportes | Não precisa |
| Camada | 0,2 mm |
| Paredes | 3 perímetros |
| Preenchimento | 30 % ou mais |

## Domo difusor

| Por cima | Por baixo |
|---|---|
| ![Domo, por cima](img/domo.jpg) | ![Domo, por baixo](img/domo-baixo.jpg) |

- Meia esfera de 15 mm com parede de 0,7 mm. Ela encaixa por cima do módulo
  GY-302, preso pelas bordas da plaquinha.
- O lado dos pinos do GY-302 fica aberto, para os pinos e os fios.
- Serve tanto na [PCB da placa do sensor](../placa-sensor/README.md) quanto
  numa placa feita à mão, desde que o GY-302 fique com os componentes para
  cima.
- **Meça a largura do seu GY-302** com paquímetro: os vendedores mostram
  13,9 mm ou 13,5 mm. Use o arquivo com a medida mais próxima.
  - Se ficar folgado, um pedaço de fita dupla-face fina resolve.
  - Se ficar apertado, lixe a parte de dentro das paredes.
- Ao colocar ou tirar o domo, troque o difusor no menu: **DIFFUSER → DOME**
  ou **FLAT**. Cada modo tem a sua própria calibração.

### Impressão

| Opção | Valor |
|---|---|
| Material | PLA ou PETG **branco** (natural/leitoso também serve) |
| Posição | Lado aberto na mesa, domo para cima (já vem assim no arquivo) |
| Suportes | Não precisa (a tampa faz uma ponte de 14 mm) |
| Camada | 0,12–0,16 mm |
| Preenchimento | 100 % |

A parede fina do domo espalha a luz. Se a borda da tampa deixar passar luz
demais, pinte a parte de fora da tampa e as paredes de preto, deixando só o
domo branco.

## Medidas usadas (confira com as suas peças)

| Medida | Valor | Fonte |
|---|---|---|
| M5StickC Plus | 48,0 × 24,0 × 13,5 mm | Página e modelo 3D oficiais da M5Stack |
| Posição dos botões laterais | B a 9–12,5 mm do centro (lado do HAT); ligar a 14,5–18,5 mm (lado do USB) | Modelo 3D oficial da M5Stack |
| GY-302 | 18,5 × 13,9 mm (ou 13,5) × 1,6 mm | Anúncios de vendedores |
| Pé da sapata | 17,8 × 17,0 × 1,9 mm, haste de 11 mm | Valores usuais da ISO 518 (não conferidos com o texto da norma) |

Imprima primeiro o suporte e confira o encaixe na câmera e no Stick antes de
gastar material com mais peças. Se precisar ajustar, todas as medidas são
parâmetros no começo do `fotometro_case.py`. Os principais:

- `FIT`: folga do Stick;
- `FOOT_W` e `FOOT_T`: pé da sapata;
- `GY_WIDTHS`: larguras do GY-302;
- `DOME_Y`: posição do domo.

## Como gerar os arquivos de novo

Precisa do FreeCAD 1.x. Com o flatpak:

```sh
cd hardware/case
flatpak run --command=freecadcmd org.freecad.FreeCAD -c \
  "CASE_DIR='$PWD'; exec(open(CASE_DIR + '/fotometro_case.py').read())"
```

O script recria `stl/`, `3mf/` e `step/`.

## Licença

- Peças (STL, 3MF, STEP, imagens): **CC BY 4.0**.
- Script `fotometro_case.py`: **MIT**.

Fotômetro M5 — Rômulo Fernandes Evangelista —
https://github.com/romulofer/fotometro-m5
