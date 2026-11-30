# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
#
# Usage: python3 scripts/make_docs.py docs   (needs reportlab and the DejaVu fonts)
# Generates docs/manual-de-uso.pdf and docs/roteiro-de-teste.pdf.
import sys
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.graphics.shapes import Drawing, Rect, String
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (KeepTogether, PageBreak, Paragraph, SimpleDocTemplate, Spacer,
                                Table, TableStyle)

OUT = sys.argv[1]
FONTS = "/usr/share/fonts/truetype/dejavu/"
pdfmetrics.registerFont(TTFont("Sans", FONTS + "DejaVuSans.ttf"))
pdfmetrics.registerFont(TTFont("Sans-Bold", FONTS + "DejaVuSans-Bold.ttf"))
pdfmetrics.registerFont(TTFont("Mono", FONTS + "DejaVuSansMono.ttf"))
pdfmetrics.registerFont(TTFont("Mono-Bold", FONTS + "DejaVuSansMono-Bold.ttf"))
from reportlab.lib.fonts import addMapping
addMapping("Sans", 0, 0, "Sans")
addMapping("Sans", 1, 0, "Sans-Bold")
addMapping("Mono", 0, 0, "Mono")
addMapping("Mono", 1, 0, "Mono-Bold")

INK = colors.HexColor("#1d2421")
ACCENT = colors.HexColor("#1f6b3a")
MUTED = colors.HexColor("#5b6660")
RULE = colors.HexColor("#c9d3cd")
SHADE = colors.HexColor("#eef3f0")
WARN_BG = colors.HexColor("#fff6e0")
WARN_RULE = colors.HexColor("#d9a520")
GREEN = colors.HexColor("#00fc00")       # 0x07E0
DARK_GREEN = colors.HexColor("#007c00")  # 0x03E0

VERSION = "0.8.9"
AUTHOR = "Rômulo Fernandes Evangelista"

base = dict(fontName="Sans", textColor=INK, leading=14.5, fontSize=10.2)
S = {
    "title": ParagraphStyle("title", **{**base, "fontName": "Sans-Bold", "fontSize": 24,
                                        "leading": 29, "textColor": ACCENT, "spaceAfter": 4}),
    "subtitle": ParagraphStyle("subtitle", **{**base, "fontSize": 12, "leading": 16,
                                              "textColor": MUTED, "spaceAfter": 14}),
    "h1": ParagraphStyle("h1", **{**base, "fontName": "Sans-Bold", "fontSize": 15, "leading": 19,
                                  "textColor": ACCENT, "spaceBefore": 14, "spaceAfter": 6}),
    "h2": ParagraphStyle("h2", **{**base, "fontName": "Sans-Bold", "fontSize": 11.5,
                                  "leading": 15, "spaceBefore": 9, "spaceAfter": 3}),
    "body": ParagraphStyle("body", **{**base, "spaceAfter": 5}),
    "bullet": ParagraphStyle("bullet", **{**base, "leftIndent": 14, "bulletIndent": 3,
                                          "spaceAfter": 2.5}),
    "cell": ParagraphStyle("cell", **{**base, "fontSize": 9.2, "leading": 12.2}),
    "cellb": ParagraphStyle("cellb", **{**base, "fontName": "Sans-Bold", "fontSize": 9.2,
                                        "leading": 12.2}),
    "caption": ParagraphStyle("caption", **{**base, "fontSize": 8.8, "leading": 11.5,
                                            "textColor": MUTED, "alignment": TA_CENTER,
                                            "spaceAfter": 8}),
    "note": ParagraphStyle("note", **{**base, "fontSize": 9.6, "leading": 13.5}),
}


def P(text, style="body"):
    return Paragraph(text, S[style])


def bullets(items):
    return [Paragraph(t, S["bullet"], bulletText="•") for t in items]


def table(rows, widths, header=True, style_extra=()):
    data = [[c if not isinstance(c, str) else P(c, "cellb" if (header and i == 0) else "cell")
             for c in row] for i, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    cmds = [
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
        ("TOPPADDING", (0, 0), (-1, -1), 4),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
        ("LEFTPADDING", (0, 0), (-1, -1), 5),
        ("RIGHTPADDING", (0, 0), (-1, -1), 5),
    ]
    if header:
        cmds += [("BACKGROUND", (0, 0), (-1, 0), SHADE), ("LINEBELOW", (0, 0), (-1, 0), 0.8, ACCENT)]
    t.setStyle(TableStyle(cmds + list(style_extra)))
    return t


def note(text, warn=False):
    t = Table([[P(text, "note")]], colWidths=[170 * mm])
    t.setStyle(TableStyle([
        ("BACKGROUND", (0, 0), (-1, -1), WARN_BG if warn else SHADE),
        ("LINEBEFORE", (0, 0), (0, -1), 2.5, WARN_RULE if warn else ACCENT),
        ("TOPPADDING", (0, 0), (-1, -1), 6), ("BOTTOMPADDING", (0, 0), (-1, -1), 6),
        ("LEFTPADDING", (0, 0), (-1, -1), 9), ("RIGHTPADDING", (0, 0), (-1, -1), 8),
    ]))
    return t


# ---- Screen mock-ups (240 x 135 px, drawn at scale) ----

class Screen:
    def __init__(self, scale=0.95):
        self.k = scale
        self.d = Drawing(240 * scale + 8, 135 * scale + 8)
        self.d.add(Rect(0, 0, 240 * scale + 8, 135 * scale + 8, fillColor=colors.HexColor("#2a2f2c"),
                        strokeColor=None, rx=6, ry=6))
        self.d.add(Rect(4, 4, 240 * scale, 135 * scale, fillColor=colors.black, strokeColor=None))

    def text(self, x, y, s, size=11, color=GREEN, bold=False, anchor="start", inverted=False):
        k = self.k
        font = "Mono-Bold" if bold else "Mono"
        px, py = 4 + x * k, 4 + (135 - y - size * 0.8) * k
        if inverted:
            w = pdfmetrics.stringWidth(s, font, size * k)
            left = px - (w if anchor == "end" else 0)
            self.d.add(Rect(left - 2, py - 2.5, w + 4, size * k * 0.95 + 1.5, fillColor=GREEN,
                            strokeColor=None))
            color = colors.black
        self.d.add(String(px, py, s, fontName=font, fontSize=size * k, fillColor=color,
                          textAnchor=anchor))

    def rowbar(self, y, h):
        k = self.k
        self.d.add(Rect(4, 4 + (135 - y - h) * k, 240 * k, h * k, fillColor=GREEN, strokeColor=None))

    def battery(self, pct="25%"):
        k = self.k
        self.text(208, 4, pct, 9, GREEN, anchor="end")
        self.d.add(Rect(4 + 212 * k, 4 + (135 - 15) * k, 20 * k, 10 * k, fillColor=None,
                        strokeColor=GREEN, strokeWidth=1))
        self.d.add(Rect(4 + 214 * k, 4 + (135 - 13) * k, 5 * k, 6 * k, fillColor=GREEN,
                        strokeColor=None))
        self.d.add(Rect(4 + 232 * k, 4 + (135 - 12) * k, 2 * k, 4 * k, fillColor=GREEN,
                        strokeColor=None))


def screen_quick():
    s = Screen()
    s.text(6, 4, "PLANO", 9, DARK_GREEN)
    s.battery("87%")
    s.text(6, 27, "ISO 400", 13, inverted=True)
    s.text(126, 27, "f/8", 13, DARK_GREEN)
    s.text(6, 56, "1/60", 30, GREEN, bold=True)
    s.text(234, 57, "CALC", 9, DARK_GREEN, anchor="end")
    s.text(234, 75, "VELOC", 9, DARK_GREEN, anchor="end")
    s.text(6, 117, "A:+  B:-  PWR:prox", 9, GREEN)
    return s.d


def screen_reading():
    s = Screen()
    s.text(6, 4, "DOMO", 9, DARK_GREEN)
    s.text(66, 4, "COMP +1/3", 9, DARK_GREEN)
    s.battery("87%")
    s.text(6, 27, "ISO 400", 13, DARK_GREEN)
    s.text(126, 27, "f/5.6", 13, DARK_GREEN)
    s.text(6, 56, "1/250", 30, GREEN, bold=True)
    s.text(234, 57, "CALC", 9, DARK_GREEN, anchor="end")
    s.text(234, 75, "VELOC", 9, DARK_GREEN, anchor="end")
    s.text(6, 96, "+0.2 EV", 9, DARK_GREEN)
    s.text(6, 117, "EV100 12.3", 9, DARK_GREEN)
    return s.d


def screen_menu():
    s = Screen()
    s.text(6, 4, "MENU 4/14", 8, DARK_GREEN)
    s.text(234, 4, "B:prox PWR:ant", 8, DARK_GREEN, anchor="end")
    rows = [("ABERTURA", "f/8"), ("VELOCIDADE", "CALC"), ("COMPENSACAO", "0"),
            ("DIFUSOR", "PLANO"), ("CALIB PLANO", "0.0")]
    for i, (label, value) in enumerate(rows):
        y = 22 + i * 22
        if i == 2:
            s.rowbar(y, 20)
            s.text(6, y + 3, label, 9, colors.black)
            s.text(234, y + 3, value, 9, colors.black, anchor="end")
        else:
            s.text(6, y + 3, label, 9, DARK_GREEN)
            s.text(234, y + 3, value, 9, DARK_GREEN, anchor="end")
    return s.d


def screen_edit():
    s = Screen()
    s.text(6, 4, "EDITA  A:+  PWR:-  B:ok", 9, DARK_GREEN)
    rows = [("ABERTURA", "f/8"), ("VELOCIDADE", "CALC"), ("COMPENSACAO", "+2/3"),
            ("DIFUSOR", "PLANO"), ("CALIB PLANO", "0.0")]
    for i, (label, value) in enumerate(rows):
        y = 22 + i * 22
        if i == 2:
            s.text(6, y + 3, label, 9, GREEN)
            s.text(234, y + 3, "< " + value + " >", 9, anchor="end", inverted=True)
        else:
            s.text(6, y + 3, label, 9, DARK_GREEN)
            s.text(234, y + 3, value, 9, DARK_GREEN, anchor="end")
    return s.d


def figure(drawing, caption):
    t = Table([[drawing]], colWidths=[170 * mm])
    t.setStyle(TableStyle([("ALIGN", (0, 0), (-1, -1), "CENTER")]))
    return KeepTogether([t, P(caption, "caption")])


def two_figures(d1, c1, d2, c2):
    t = Table([[d1, d2], [P(c1, "caption"), P(c2, "caption")]], colWidths=[85 * mm, 85 * mm])
    t.setStyle(TableStyle([("ALIGN", (0, 0), (-1, -1), "CENTER"),
                           ("VALIGN", (0, 0), (-1, -1), "TOP")]))
    return t


def page_decor(title):
    def draw(canvas, doc):
        canvas.saveState()
        canvas.setFont("Sans", 8)
        canvas.setFillColor(MUTED)
        canvas.drawString(20 * mm, 12 * mm, f"Fotômetro M5 · {title} · firmware v{VERSION}")
        canvas.drawRightString(190 * mm, 12 * mm, f"{doc.page}")
        canvas.drawString(20 * mm, 8.5 * mm,
                          f"© 2026 {AUTHOR} · CC BY 4.0 · github.com/romulofer/fotometro-m5")
        canvas.setStrokeColor(RULE)
        canvas.line(20 * mm, 15.5 * mm, 190 * mm, 15.5 * mm)
        canvas.restoreState()
    return draw


def build(path, title, story):
    doc = SimpleDocTemplate(path, pagesize=A4, leftMargin=20 * mm, rightMargin=20 * mm,
                            topMargin=18 * mm, bottomMargin=22 * mm, title=f"Fotômetro M5 — {title}",
                            author=AUTHOR)
    deco = page_decor(title)
    doc.build(story, onFirstPage=deco, onLaterPages=deco)


W = 170 * mm

# =====================================================================
# Manual
# =====================================================================

def manual():
    st = []
    st.append(P("Fotômetro M5", "title"))
    st.append(P(f"Manual de uso · firmware v{VERSION} · 30/11/2026", "subtitle"))
    st.append(P(
        "O Fotômetro M5 é um fotômetro de <b>luz incidente</b> para fotografia analógica, feito com "
        "um M5StickC Plus e um sensor de luz BH1750 (módulo GY-302). Você fixa dois dos três "
        "parâmetros de exposição (ISO, abertura, velocidade) e o aparelho calcula o terceiro."))

    st.append(P("1. Os botões", "h1"))
    st.append(P(
        "Segure o aparelho com a tela virada para você e a porta USB-C embaixo. Ele tem três botões:"))
    st.append(table([
        ["Botão", "Onde fica", "Uso principal"],
        ["<b>A</b>", "Botão grande na frente, abaixo da tela, com a marca “M5”",
         "Medir; entrar e editar no menu; aumentar valor; acordar do deep sleep"],
        ["<b>B</b>", "Botão pequeno na lateral direita",
         "Trocar o parâmetro calculado; abrir e fechar o menu; próximo item; confirmar"],
        ["<b>PWR</b>", "Botão pequeno na lateral esquerda",
         "Ligar e desligar; ajuste rápido dos valores fixos; no menu, item anterior e diminuir "
         "valor"],
    ], [18 * mm, 62 * mm, 90 * mm]))
    st.append(Spacer(1, 6))
    st.append(P("Dois tipos de toque:", "h2"))
    st += bullets([
        "<b>Clique:</b> toque rápido, com menos de meio segundo.",
        "<b>Longo:</b> segure por cerca de 1 segundo (o mínimo é 0,7 s). A ação acontece enquanto "
        "você ainda está segurando; depois é só soltar.",
    ])
    st.append(P("Ao usar, deixe o aparelho na horizontal (paisagem). A tela gira sozinha entre as duas "
                "posições deitadas: vire o aparelho 180° e, em meio segundo, o texto fica de pé de "
                "novo. Na vertical (retrato) e deitado na mesa, a tela não gira."))

    st.append(P("2. Ligar e desligar", "h1"))
    st.append(table([
        ["Ação", "Como fazer", "O que acontece"],
        ["<b>Ligar</b>", "Segure o <b>PWR</b> por cerca de 2 s, até a tela acender.",
         "O aparelho liga na tela de medição, com as configurações salvas."],
        ["<b>Desligar completamente</b>", "Segure o <b>PWR</b> por cerca de <b>6 s</b>, até a tela "
         "apagar. Ou, no menu, item <b>DESLIGAR</b> com <b>A longo</b>.", "Desligamento pelo chip de energia (AXP192). Nesse estado, o botão A não acorda o "
         "aparelho: só o PWR liga de novo. A última leitura se perde, mas as configurações ficam."],
        ["<b>Deep sleep</b> (repouso)", "Automático: não aperte nada durante o tempo do timeout "
         "(padrão: 10 s). Veja a seção 9.", "A tela apaga e o consumo cai muito. Para acordar, "
         "aperte o <b>A</b>."],
    ], [36 * mm, 62 * mm, 72 * mm]))
    st.append(Spacer(1, 6))
    st.append(note(
        "<b>Com o cabo USB ligado</b>, o aparelho é alimentado pelo USB e pode voltar a ligar "
        "sozinho depois do desligamento. Para desligar de vez, desconecte o cabo antes de segurar o "
        "PWR por 6 s."))
    st.append(Spacer(1, 4))
    st.append(P("Para carregar a bateria (120 mAh), ligue o cabo USB-C. Durante a carga aparece um raio "
                "ao lado do ícone da bateria. Com menos de 10%, o ícone fica invertido (fundo verde)."))

    st.append(P("3. A tela de medição", "h1"))
    st.append(two_figures(
        screen_reading(), "Depois de medir (exemplo): domo, compensação +1/3, 1/250 calculado.",
        screen_quick(), "Ajuste rápido (PWR): o ISO selecionado aparece invertido."))
    st.append(table([
        ["Linha", "O que mostra"],
        ["Topo", "Difusor ativo (<b>PLANO</b> ou <b>DOMO</b>), compensação (só quando é diferente de "
         "0, ex.: <b>COMP +1/3</b>) e bateria em %. Com o USB ligado, aparece um raio."],
        ["Valores fixos", "Os dois parâmetros que você fixou, em verde escuro (ex.: ISO 400 e f/8). "
         "No ajuste rápido, o que está sendo mudado aparece invertido."],
        ["Valor calculado", "Em fonte grande e verde claro. À direita, <b>CALC</b> e qual parâmetro é "
         "calculado: <b>VELOC</b> (velocidade) ou <b>ABERT</b> (abertura). No modo ISO, o próprio "
         "valor já diz “ISO”. Antes da primeira medição aparece <b>--</b>."],
        ["Erro", "Diferença entre o valor exato e o valor mostrado, que é arredondado para a escala "
         "de terços (ex.: <b>+0.2 EV</b>). Some quando o arredondamento é exato."],
        ["MEM", "A leitura é a última de antes do deep sleep, e não uma medição nova. O valor "
         "calculado fica em verde escuro até você medir de novo."],
        ["Base", "<b>EV100</b> medido (já corrigido pela calibração e pela compensação). À direita, "
         "<b>OVER</b> ou <b>UNDER</b> invertidos quando o resultado passa do limite da escala, com "
         "quantos EV faltam. <b>SAT</b> invertido: o sensor saturou (luz forte demais). "
         "<b>...</b> = medindo. <b>SEM SENSOR</b> = sensor ausente ou com mau contato. No ajuste "
         "rápido, a base mostra <b>A:+  B:-  PWR:prox</b>."],
    ], [30 * mm, 140 * mm]))

    st.append(P("4. Como medir", "h1"))
    st += bullets([
        "Escolha o difusor no menu: <b>DOMO</b> para retrato e luz lateral; <b>PLANO</b> para medir "
        "cada fonte de luz separadamente.",
        "Fixe os dois valores que você quer (seções 6 e 7).",
        "Fique <b>na posição do assunto</b> e aponte o sensor <b>para a câmera</b>.",
        "Dê um <b>clique no A</b>. Durante a medição (de 0,1 a 0,9 s) aparece <b>...</b>; depois, "
        "o valor calculado fica congelado até a próxima medição.",
        "Leia o valor grande. Com <b>OVER</b> ou <b>UNDER</b>, a combinação fixa não alcança: mude um "
        "dos valores fixos pelo número de EV indicado.",
        "Para medir a razão de contraste, aponte o sensor para cada fonte de luz e compare os EV.",
    ])
    st.append(P("Teste rápido de calibração: ao meio-dia, sol pleno sem nuvens, o resultado deve ficar "
                "perto de f/16 com velocidade 1/ISO (EV100 ≈ 15). Se não ficar, ajuste o item "
                "CALIB do difusor que você está usando."))
    st.append(note("Se aparecer <b>SEM SENSOR</b>, confira a ligação do sensor (seção 11) e clique no "
                   "A de novo. O resultado anterior some, porque ele era de outra luz.", warn=True))

    st.append(P("5. Escolher o que é calculado", "h1"))
    st.append(P("Na tela de medição, cada <b>clique no B</b> troca o parâmetro calculado, nesta ordem:"))
    st.append(table([
        ["Modo", "Você fixa", "O aparelho calcula", "Na tela"],
        ["1", "ISO + abertura", "Velocidade", "valor grande + CALC VELOC"],
        ["2", "ISO + velocidade", "Abertura", "valor grande (f/…) + CALC ABERT"],
        ["3", "Abertura + velocidade", "ISO", "valor grande (ISO …)"],
    ], [16 * mm, 46 * mm, 40 * mm, 68 * mm]))
    st.append(Spacer(1, 5))
    st.append(P("Depois do modo 3, ele volta ao 1. Com uma leitura na tela, o parâmetro que deixa de ser "
                "calculado fica fixo com o último valor calculado, então o resultado continua coerente "
                "com a mesma luz. A escolha fica salva."))

    st.append(P("6. Ajuste rápido dos valores fixos (sem abrir o menu)", "h1"))
    st.append(P("Na tela de medição, um <b>clique no PWR</b> seleciona o primeiro valor fixo (ele fica "
                "invertido). O valor calculado se atualiza a cada passo, com a mesma leitura."))
    st.append(table([
        ["Botão", "No ajuste rápido"],
        ["<b>A</b> clique", "+1 terço no valor selecionado"],
        ["<b>B</b> clique", "−1 terço no valor selecionado"],
        ["<b>PWR</b> clique", "passa para o segundo valor fixo; no segundo, encerra o ajuste"],
        ["4 s sem apertar nada", "encerra o ajuste"],
        ["<b>B</b> longo", "encerra o ajuste e abre o menu"],
        ["<b>A</b> longo", "encerra o ajuste e passa para o próximo nível de brilho"],
    ], [40 * mm, 130 * mm]))
    st.append(Spacer(1, 5))
    st.append(P("Os valores mudados ficam salvos ao encerrar o ajuste, e também se o aparelho dormir no "
                "meio dele. Enquanto o ajuste está aberto, o A não mede: para medir, encerre o ajuste "
                "(PWR até sair, ou espere 4 s)."))

    st.append(P("7. Menu de configuração", "h1"))
    st.append(P("<b>Abrir o menu:</b> na tela de medição, <b>B longo</b>. <b>Fechar:</b> <b>B longo</b> "
                "de novo, ou o item <b>SAIR</b> com o <b>A</b>."))
    st.append(two_figures(
        screen_menu(), "Navegando: a linha selecionada fica invertida.",
        screen_edit(), "Editando: o valor aparece entre &lt; &gt;."))
    st.append(table([
        ["Navegando", "Editando um item"],
        ["<b>B</b> clique: próximo item<br/><b>PWR</b> clique: item anterior<br/>"
         "<b>A</b> clique: editar o item (ou abrir a tela)<br/><b>B</b> longo: sair do menu",
         "<b>A</b> clique: +1 passo<br/><b>PWR</b> clique: −1 passo<br/>"
         "<b>B</b> clique: confirmar e voltar à lista<br/><b>B</b> longo: confirmar e sair do menu"],
    ], [85 * mm, 85 * mm]))
    st.append(Spacer(1, 5))
    st.append(P("O cabeçalho mostra a posição na lista (ex.: <b>MENU 4/14</b>). Os itens, em ordem:"))
    st.append(table([
        ["Item", "O que ajusta", "Valores", "Padrão"],
        ["1 a 3", "<b>ISO</b>, <b>ABERTURA</b> e <b>VELOCIDADE</b>. O que está sendo calculado mostra "
         "<b>CALC</b> e não abre para edição (troque o modo com o B na tela de medição).",
         "Escala de terços: ISO 6–6400, f/1–f/32, 30 s–1/4000", "ISO 400, f/8, 1/125"],
        ["4", "<b>COMPENSACAO</b>: + dá mais exposição (velocidade mais lenta, abertura maior, ISO "
         "sugerido maior)", "−3 a +3 EV, em terços", "0"],
        ["5", "<b>DIFUSOR</b>: PLANO (sensor nu) ou DOMO. Qualquer passo alterna.", "PLANO / DOMO",
         "PLANO"],
        ["6", "<b>CALIB PLANO</b> / <b>CALIB DOMO</b>: correção do difusor ativo. Cada difusor tem a "
         "sua.", "−3.0 a +3.0 EV, passos de 0.1", "0.0"],
        ["7", "<b>TIMEOUT</b>: tempo sem apertar nada até o deep sleep", "5, 10, 20, 30, 60 s, NUNCA",
         "10 s"],
        ["8", "<b>BRILHO</b> da tela. Muda na hora, enquanto você edita.", "10, 25, 50, 75, 100%",
         "50%"],
        ["9", "<b>IDIOMA</b> (LANGUAGE): idioma da tela. Qualquer passo alterna, e o menu muda na "
         "hora.", "ENGLISH / PORTUGUES", "ENGLISH"],
        ["10", "<b>APOIE</b>: QR codes de doação", "—", "—"],
        ["11", "<b>SOBRE</b>: versão, autor, licença", "—", "—"],
        ["12", "<b>DEBUG</b>: bateria e última leitura do sensor", "—", "—"],
        ["13", "<b>DESLIGAR</b>: desliga o aparelho por completo, como segurar o PWR por 6 s. "
         "Pede <b>A longo</b> (o clique não faz nada), para não desligar sem querer.", "—", "—"],
        ["14", "<b>SAIR</b>: volta à tela de medição", "—", "—"],
    ], [13 * mm, 80 * mm, 50 * mm, 27 * mm]))
    st.append(Spacer(1, 5))
    st.append(P("Os valores ficam salvos quando você confirma, e sobrevivem ao deep sleep e ao "
                "desligamento. O valor calculado na tela de medição é atualizado na hora quando você "
                "muda ISO, compensação, difusor ou calibração. Se o aparelho dormir no meio de uma "
                "edição, ela é confirmada e salva."))
    st.append(P("Atalho de brilho", "h2"))
    st.append(P("Na tela de medição, <b>A longo</b> passa para o próximo nível de brilho "
                "(50 → 75 → 100 → 10 → 25 → 50%) e salva. Serve para ler a tela no sol sem abrir o "
                "menu. O A longo não mede."))

    st.append(P("8. Outras telas", "h1"))
    st.append(table([
        ["Tela", "Conteúdo", "Botões"],
        ["APOIE", "Primeiro o QR do <b>Pix</b> (BR Code estático: o app do banco lê direto e você "
         "digita o valor), com a chave em texto. O <b>B</b> passa para o QR do Buy Me a Coffee. A "
         "legenda fica embaixo de cada QR.", "B: troca · A: volta"],
        ["SOBRE", "Nome, versão, autor, licença (MIT / CC BY 4.0) e endereço do repositório.",
         "A: volta"],
        ["DEBUG", "Tensão (mV) e corrente (mA) da bateria, nível bruto e médio, se está carregando e "
         "a última leitura do sensor (raw, MTreg, modo, lux). Atualiza a cada 1 s. Também mostra o "
         "consumo médio do último deep sleep (<b>SONO … mA … h</b>, para sonos de pelo menos 10 min) "
         "e quanto a bateria já gastou desde a última carga (<b>DESC … mAh</b>).", "A: volta"],
    ], [22 * mm, 108 * mm, 40 * mm]))

    st.append(P("9. Deep sleep (repouso)", "h1"))
    st += bullets([
        "<b>Entra sozinho</b> depois do timeout sem apertar nenhum botão (padrão: 10 s). Não existe "
        "botão para dormir: para dormir rápido, use o timeout de 5 s.",
        "<b>Aviso:</b> 2 s antes de dormir, o brilho cai bastante. Qualquer botão cancela o aviso e "
        "reinicia a contagem (cada botão também faz a sua ação normal: o A, por exemplo, mede de novo).",
        "Cada botão apertado reinicia a contagem. Durante uma medição o aparelho não dorme.",
        "<b>Acordar:</b> clique no <b>A</b> e solte. O aparelho reinicia em cerca de 1 s. Esse clique só "
        "acorda: ele não mede.",
        "Ao acordar, as configurações voltam e a última leitura aparece com <b>MEM</b>. Meça de novo "
        "antes de fotografar se a luz mudou.",
        "Os botões B e PWR não acordam o aparelho. Segurar o PWR por 6 s desliga de vez.",
        "Com o timeout em <b>NUNCA</b>, o aparelho não dorme (gasta a bateria mais rápido).",
    ])

    st.append(P("10. Referência rápida", "h1"))
    st.append(table([
        ["Tela", "A clique", "A longo", "B clique", "B longo", "PWR clique"],
        ["Medição", "medir", "próximo brilho", "trocar o calculado", "abrir o menu", "ajuste rápido"],
        ["Ajuste rápido", "+1 terço", "brilho (sai)", "−1 terço", "menu (sai)", "próximo / sair"],
        ["Menu (navegando)", "editar / abrir", "em DESLIGAR: desliga", "próximo item", "sair do menu",
         "item anterior"],
        ["Menu (editando)", "+1 passo", "—", "confirmar", "confirmar e sair", "−1 passo"],
        ["Apoie", "voltar", "—", "trocar QR", "—", "—"],
        ["Sobre / Debug", "voltar", "—", "—", "—", "—"],
        ["Deep sleep", "acordar", "—", "—", "—", "—"],
        ["Desligado", "—", "—", "—", "—", "PWR 2 s: ligar"],
    ], [29 * mm, 25 * mm, 25 * mm, 31 * mm, 30 * mm, 30 * mm]))
    st.append(Spacer(1, 4))
    st.append(P("PWR segurado por 6 s: desliga completamente, em qualquer tela."))

    st.append(P("11. Ligação do sensor", "h1"))
    st.append(P("O GY-302 fica numa placa soldada, ligada ao conector do HAT (a fileira de 8 furos no "
                "topo do Stick). Os pinos do conector, a partir do GND: "
                "GND · 5V→ · G26 · G36/G25 · G0 · BAT · 3V3 · 5V←."))
    st.append(table([
        ["GY-302", "Stick (conector do HAT)", "Observação"],
        ["VCC", "<b>3V3</b> (pino 7)", "Nunca no 5V→ nem no BAT"],
        ["GND", "<b>GND</b> (pino 1)", ""],
        ["SCL", "<b>G0</b> (pino 5)", "O G0 decide o modo de boot: em nível baixo no reset, o Stick "
         "entra em modo de gravação e a tela fica apagada"],
        ["SDA", "<b>G26</b> (pino 3)", ""],
        ["ADDR", "<b>GND</b>", "Obrigatório: solto, o sensor responde em outro endereço (0x5C) e o "
         "aparelho mostra SEM SENSOR"],
    ], [22 * mm, 48 * mm, 100 * mm]))
    st.append(Spacer(1, 4))
    st.append(P("O módulo já tem resistores de pull-up de 4,7 kΩ no SDA e no SCL. Um 4,7 kΩ extra entre "
                "G0 e 3V3 é opcional. O sensor também pode ir na porta Grove (SDA G32, SCL G33, VCC nos "
                "5 V)."))
    st.append(P("Há também uma PCB pronta para encomendar, com Gerbers, pinagem e passo a passo de "
                "montagem, em <b>hardware/placa-sensor</b> no repositório."))
    st.append(note("<b>Detecção automática:</b> ao ligar, o firmware procura o sensor no conector do HAT "
                   "(SDA G26, SCL G0), no <b>Hat DLight</b> oficial da M5Stack (que encaixa direto no HAT, "
                   "mas usa SDA no G0 e SCL no G26) e na porta Grove. Não é preciso mudar nada no "
                   "firmware. Se o sensor for trocado de lugar com o aparelho ligado, a próxima medição "
                   "procura de novo."))
    build(OUT + "/manual-de-uso.pdf", "Manual de uso", st)


# =====================================================================
# Test script
# =====================================================================

CHECK = "☐ ok<br/>☐ falhou"


def step_table(steps):
    rows = [["#", "Faça", "Observe / espere", "Resultado"]]
    for n, do, expect in steps:
        rows.append([P(f"<b>{n}</b>", "cell"), P(do, "cell"), P(expect, "cell"), P(CHECK, "cell")])
    return table(rows, [10 * mm, 66 * mm, 70 * mm, 24 * mm])


def test(st, code, title, position, steps, extra=None):
    block = [P(f"{code} · {title}", "h2"),
             P(f"<b>Posição:</b> {position}", "note"), Spacer(1, 3), step_table(steps)]
    if extra:
        block += [Spacer(1, 3), P(extra, "note")]
    block.append(Spacer(1, 4))
    st.append(KeepTogether(block))


def roteiro():
    st = []
    st.append(P("Fotômetro M5", "title"))
    st.append(P(f"Roteiro de teste manual · firmware v{VERSION} · com o sensor", "subtitle"))
    st.append(P("Este roteiro confere, botão por botão, tudo o que o aparelho faz, com o sensor ligado "
                "no conector do HAT. Faça os testes na ordem: cada um parte do estado em que o "
                "anterior terminou. Marque ok ou falhou e anote o que viu quando o resultado for "
                "diferente do esperado."))
    st.append(table([
        ["Termo", "Significado"],
        ["clique", "toque rápido, com menos de meio segundo"],
        ["longo", "segure cerca de 1 s (a ação acontece enquanto você segura); depois solte"],
        ["A / B / PWR", "A: botão grande da frente (“M5”). B: lateral direita. PWR: lateral esquerda "
         "(com a tela para você e o USB-C embaixo)"],
        ["mesa", "aparelho deitado numa superfície, tela e sensor para cima"],
        ["em pé", "aparelho em paisagem, apoiado num dos lados compridos, tela virada para você"],
    ], [28 * mm, 142 * mm]))
    st.append(Spacer(1, 6))
    st.append(P("Antes de começar", "h2"))
    st += bullets([
        "O firmware atual já está gravado no Stick (versão v0.8.9 na tela SOBRE).",
        "Tela em português: o aparelho sai de fábrica em inglês. Para trocar: <b>B longo</b> (MENU), "
        "<b>B</b> 8 vezes até <b>LANGUAGE</b> (9/14), <b>A</b>, <b>A</b>, <b>B longo</b>. O roteiro "
        "usa os textos em português.",
        "Configurações nos padrões: modo velocidade, ISO 400, f/8, 1/125, compensação 0, PLANO, "
        "calibração 0.0, timeout 10 s, brilho 50%. Se algo estiver diferente, ajuste pelo menu.",
        "Faça os testes num cômodo iluminado, com a luz estável (sem sol entrando e saindo de nuvens). "
        "Os valores medidos dependem da luz: o roteiro diz o que deve mudar, não o número exato.",
        "Tenha um cronômetro (o do celular serve), uma lanterna e um celular com câmera para ler o QR.",
        "Carregue a bateria por alguns minutos e <b>desconecte o cabo USB</b>. Só o T17 e o T22 usam o cabo.",
    ])

    test(st, "T1", "Ligar a frio", "mesa.", [
        (1, "Se a tela estiver acesa, segure o <b>PWR</b> por <b>6 s</b> até apagar.",
         "A tela apaga."),
        (2, "Segure o <b>PWR</b> por <b>2 s</b> e solte.",
         "A tela acende em cerca de 1 s, na tela de medição."),
        (3, "Leia a tela sem apertar nada (você tem 10 s).",
         "Topo: <b>PLANO</b> e a bateria em %. Meio: <b>ISO 400</b> e <b>f/8</b> em verde escuro. "
         "Valor grande: <b>--</b>, com <b>CALC</b> / <b>VELOC</b> à direita. Base: <b>EV100 --</b>. "
         "Nenhuma cor além de verde e preto. <b>Não</b> aparece SEM SENSOR."),
    ])
    test(st, "T2", "Medir", "mesa, sensor para cima, longe de sombras.", [
        (1, "Clique no <b>A</b>.",
         "Por um instante aparece <b>...</b> na base. Depois: valor grande em verde claro (ex.: "
         "<b>1/30</b>), o erro em EV quando houver (ex.: <b>+0.2 EV</b>) e o <b>EV100</b> na base."),
        (2, "Clique no <b>A</b> mais 2 vezes, com 1 s entre elas.",
         "O resultado se repete (o EV100 varia no máximo 0.1 ou 0.2)."),
        (3, "Tape o sensor com o dedo e clique no <b>A</b>.",
         "Valor bem mais lento (vários segundos). Se passar do limite, o valor grande para em "
         "<b>30\"</b> com <b>UNDER</b> invertido à direita da base (ex.: <b>UNDER 1.3</b>)."),
        (4, "Destape, aponte uma lanterna forte a 2 cm do sensor e clique no <b>A</b>.",
         "O valor fica bem mais rápido (ex.: 1/1000 ou mais). Se aparecer <b>OVER</b> ou <b>SAT</b>, "
         "eles ficam invertidos."),
        (5, "Sem lanterna, clique no <b>A</b>.", "Volta a um valor parecido com o do passo 1."),
    ])
    test(st, "T3", "Aviso, deep sleep e MEM", "mesa. Não toque no aparelho.", [
        (1, "Logo depois do T2, dispare o cronômetro.", "—"),
        (2, "Espere, olhando a tela.",
         "Em cerca de <b>8 s</b> o brilho cai bastante (aviso). Em cerca de <b>10 s</b> a tela apaga."),
        (3, "Clique no <b>B</b>, depois no <b>PWR</b>.", "Nada acontece: esses botões não acordam."),
        (4, "Clique no <b>A</b> e solte.",
         "A tela acende em cerca de 1 s com a leitura de antes, o valor grande em <b>verde escuro</b> "
         "e <b>MEM</b> à direita. Esse clique não mede."),
        (5, "Clique no <b>A</b>.", "Mede de novo: o <b>MEM</b> some e o valor volta ao verde claro."),
    ])
    test(st, "T4", "Cancelar o aviso", "mesa.", [
        (1, "Espere o brilho cair (~8 s).", "Brilho baixo."),
        (2, "Logo que o brilho cair, clique no <b>A</b>.",
         "O brilho volta na hora, o aparelho mede de novo e não dorme. O aviso volta ~8 s depois."),
    ])
    test(st, "T5", "Rotação da tela", "em pé, segurando com a mão.", [
        (1, "Segure em pé, com o texto de pé, por 2 s. Clique no <b>A</b> a cada poucos segundos para "
            "o aparelho não dormir.", "O texto continua de pé."),
        (2, "Vire o aparelho <b>180°</b> (de cabeça para baixo, ainda em pé) e segure parado por 1 s.",
         "Em cerca de 0,5 s a tela gira e o texto fica de pé de novo."),
        (3, "Volte à posição inicial e segure por 1 s.", "A tela gira de volta."),
        (4, "Deite na mesa; depois segure na vertical (retrato).", "Nessas posições a tela não gira."),
    ], "Se a tela <b>não girar</b> no passo 2, anote: o eixo do acelerômetro está trocado "
       "(pendência registrada em docs/pendencias.md).")
    test(st, "T6", "Ajuste rápido dos valores fixos", "mesa. Meça uma vez antes (A).", [
        (1, "Clique no <b>PWR</b>.",
         "<b>ISO 400</b> fica invertido. A base mostra <b>A:+  B:-  PWR:prox</b>."),
        (2, "Clique no <b>A</b> 3 vezes.",
         "ISO 500, 640, <b>800</b>. A cada clique o valor calculado fica um terço mais rápido "
         "(1 ponto inteiro no total). Não mede (não aparece <b>...</b>)."),
        (3, "Clique no <b>B</b> 3 vezes.", "Volta a <b>ISO 400</b> e ao valor calculado do início."),
        (4, "Clique no <b>PWR</b>.", "Agora <b>f/8</b> fica invertido; o ISO volta ao normal."),
        (5, "Clique no <b>A</b>; depois no <b>B</b>.", "f/9 e de volta a <b>f/8</b>."),
        (6, "Clique no <b>PWR</b>.", "Sai do ajuste: nada invertido, a base volta a mostrar o EV100."),
        (7, "Clique no <b>PWR</b>, no <b>A</b> 1 vez e não aperte mais nada.",
         "ISO 500 invertido; em cerca de <b>4 s</b> o ajuste fecha sozinho e o ISO 500 fica."),
        (8, "<b>PWR</b>, <b>B</b> 1 vez e espere 4 s.", "ISO 400 de novo."),
    ])
    test(st, "T7", "Trocar o parâmetro calculado", "mesa. Com uma leitura na tela.", [
        (1, "Anote o valor calculado (ex.: 1/30). Clique no <b>B</b>.",
         "Fixos: <b>ISO 400</b> e a velocidade anotada. Valor grande: uma abertura perto de "
         "<b>f/8</b>, com <b>CALC</b> / <b>ABERT</b>."),
        (2, "Clique no <b>B</b>.",
         "Fixos: abertura e velocidade. Valor grande: um ISO perto de <b>ISO 400</b>, sem o rótulo "
         "CALC."),
        (3, "Clique no <b>B</b>.", "Volta ao modo velocidade, com CALC / VELOC."),
        (4, "Se o ISO ou a abertura fixos não forem mais 400 e f/8, use o ajuste rápido (T6) para "
            "voltar.", "ISO 400 e f/8."),
    ], "O arredondamento para terços pode deslocar um valor em 1/3 depois de dar a volta nos "
       "três modos. Isso é esperado.")
    test(st, "T8", "Navegar no menu", "mesa.", [
        (1, "<b>B longo</b> (~1 s).",
         "O menu abre enquanto você ainda segura. Cabeçalho: <b>MENU 1/14</b> e "
         "<b>B:prox PWR:ant</b>. Primeira linha (<b>ISO</b>, ISO 400) invertida."),
        (2, "Clique no <b>B</b> 3 vezes.",
         "2/14 ABERTURA (f/8), 3/14 VELOCIDADE (<b>CALC</b>), <b>4/14 COMPENSACAO</b> (0)."),
        (3, "Clique no <b>PWR</b> 4 vezes.",
         "Volta ao 3/14, 2/14, 1/14 e dá a volta para o <b>14/14 SAIR</b>."),
        (4, "Clique no <b>A</b> (em SAIR).", "Volta à tela de medição."),
        (5, "<b>B longo</b>; depois <b>B longo</b> de novo.",
         "Abre o menu em 1/14 e fecha de volta para a medição."),
    ])
    test(st, "T9", "O valor calculado não é editável", "mesa.", [
        (1, "<b>B longo</b>, <b>B</b> 2 vezes (VELOCIDADE, 3/14).", "Valor <b>CALC</b>."),
        (2, "Clique no <b>A</b>.", "Nada muda: não aparece <b>&lt; &gt;</b> nem EDITA."),
        (3, "<b>B longo</b>; na medição, <b>B</b> 1 vez (modo abertura); de novo <b>B longo</b> e "
            "<b>B</b> 1 vez.", "Agora <b>ABERTURA</b> mostra CALC e VELOCIDADE mostra o valor fixo."),
        (4, "<b>B longo</b>; na medição, <b>B</b> 2 vezes.", "Volta ao modo velocidade."),
    ])
    test(st, "T10", "Editar um valor fixo pelo menu (ISO)", "mesa.", [
        (1, "<b>B longo</b> para abrir o menu (ISO selecionado). Clique no <b>A</b>.",
         "Cabeçalho: <b>EDITA  A:+  PWR:-  B:ok</b>. O valor aparece como <b>&lt; ISO 400 &gt;</b> "
         "invertido; o rótulo ISO fica em verde claro."),
        (2, "Clique no <b>A</b> 3 vezes.", "ISO 500, 640, <b>800</b>."),
        (3, "Clique no <b>PWR</b> 1 vez.", "<b>ISO 640</b>."),
        (4, "Clique no <b>B</b>.", "Sai da edição: a linha toda fica invertida, com ISO 640."),
        (5, "<b>B longo</b>.", "Tela de medição com <b>ISO 640</b> fixo e o valor calculado ajustado."),
        (6, "Volte a ISO 400 (menu ou ajuste rápido).", "ISO 400 de novo."),
    ])
    test(st, "T11", "Compensação", "mesa. Com uma leitura na tela.", [
        (1, "Menu, <b>B</b> 3 vezes (COMPENSACAO, 4/14), <b>A</b> para editar, <b>A</b> 3 vezes.",
         "<b>&lt; +1/3 &gt;</b>, <b>+2/3</b>, <b>+1</b>."),
        (2, "<b>B longo</b> (confirma e sai).",
         "No topo aparece <b>COMP +1</b>. O valor calculado fica <b>1 ponto mais lento</b> (ex.: "
         "1/30 → 1/15) e o EV100 cai 1.0."),
        (3, "Volte e deixe em <b>0</b> (PWR 3 vezes). Confirme com <b>B longo</b>.",
         "O texto COMP some e o valor volta ao de antes."),
        (4, "Opcional: edite a COMPENSACAO e clique no <b>A</b> 10 vezes.",
         "Para em <b>+3</b> (limite). Clicando no PWR, para em <b>-3</b>. Volte a 0."),
    ])
    test(st, "T12", "Difusor e calibração separada", "mesa. Com uma leitura na tela.", [
        (1, "Menu, <b>B</b> 5 vezes até <b>CALIB PLANO</b> (6/14).", "Valor <b>0.0</b>."),
        (2, "<b>PWR</b> 1 vez (DIFUSOR, 5/14), <b>A</b> para editar, <b>A</b> 1 vez, <b>B</b> clique.",
         "DIFUSOR = <b>DOMO</b>. O item de baixo passa a se chamar <b>CALIB DOMO</b>."),
        (3, "<b>B</b> 1 vez (CALIB DOMO), <b>A</b> para editar, <b>A</b> 3 vezes, <b>B</b> clique.",
         "CALIB DOMO = <b>+0.3</b>."),
        (4, "<b>PWR</b> 1 vez (DIFUSOR), <b>A</b>, <b>A</b>, <b>B</b> clique.",
         "DIFUSOR = PLANO e <b>CALIB PLANO = 0.0</b> (cada difusor guarda o seu valor)."),
        (5, "Volte a DOMO e confira CALIB DOMO.", "Continua <b>+0.3</b>."),
        (6, "<b>B longo</b> e compare com o EV100 em PLANO.",
         "Topo: <b>DOMO</b>. Com a mesma leitura, o EV100 fica cerca de 0.1 abaixo do PLANO "
         "(−0.4 do domo +0.3 da calibração)."),
        (7, "Deixe CALIB DOMO em 0.0 e o difusor em PLANO.", "Topo: <b>PLANO</b>."),
    ])
    test(st, "T13", "Brilho: menu e atalho", "mesa, num ambiente não muito claro.", [
        (1, "Menu, <b>B</b> 7 vezes (BRILHO, 8/14), <b>A</b> para editar.", "<b>&lt; 50% &gt;</b>."),
        (2, "<b>A</b> 2 vezes, devagar.",
         "75, <b>100%</b>: a tela clareia a cada passo, já durante a edição."),
        (3, "<b>PWR</b> 2 vezes; <b>B longo</b>.", "Volta a 50% e sai do menu."),
        (4, "Na medição, <b>A longo</b> 5 vezes, com 1 s entre elas.",
         "A tela fica mais clara 2 vezes (75, 100%), depois bem escura (10%), um pouco mais clara "
         "(25%) e volta ao normal (50%). Nenhuma medição é disparada (não aparece <b>...</b>)."),
        (5, "Opcional: deixe em 75%, espere dormir, acorde com A.", "Acorda com o brilho em 75%."),
    ])
    test(st, "T14", "Timeout de 5 s e acordar", "mesa.", [
        (1, "Menu, <b>B</b> 6 vezes (TIMEOUT, 7/14), <b>A</b>, <b>PWR</b> 1 vez.",
         "<b>&lt; 5 s &gt;</b>."),
        (2, "<b>B longo</b> para sair e dispare o cronômetro.",
         "Em cerca de 3 s o brilho cai; em cerca de 5 s a tela apaga."),
        (3, "Clique no <b>A</b> e solte.",
         "Acorda na medição em cerca de 1 s, com as configurações e a leitura com <b>MEM</b>."),
    ])
    test(st, "T15", "Dormir no meio de uma edição", "mesa. Timeout ainda em 5 s.", [
        (1, "<b>B longo</b> (menu, ISO), <b>A</b> para editar, <b>A</b> 3 vezes.",
         "<b>&lt; ISO 800 &gt;</b>, ainda sem confirmar."),
        (2, "Não aperte mais nada.", "Brilho cai em ~3 s; tela apaga em ~5 s."),
        (3, "Clique no <b>A</b> para acordar.",
         "Na medição, o ISO fixo é <b>ISO 800</b>: a edição foi salva."),
        (4, "<b>PWR</b>, <b>A</b> 1 vez (ISO 1000) e não aperte mais nada.",
         "O ajuste rápido fecha em 4 s; o aparelho dorme ~5 s depois do último clique."),
        (5, "Acorde com <b>A</b>.", "ISO 1000 ficou salvo. Volte o ISO a 400."),
    ])
    test(st, "T16", "Timeout NUNCA", "mesa.", [
        (1, "Menu, TIMEOUT, <b>A</b>, <b>A</b> até <b>NUNCA</b> (5 vezes), <b>B longo</b>.",
         "Sai do menu."),
        (2, "Espere <b>30 s</b> sem tocar.", "O brilho não cai e a tela não apaga."),
        (3, "Menu, TIMEOUT, <b>A</b> para editar, <b>PWR</b> 4 vezes, <b>B longo</b>.",
         "TIMEOUT volta a <b>10 s</b>."),
    ])
    test(st, "T17", "Bateria, carga e Debug", "mesa.", [
        (1, "Ligue o cabo USB-C.", "Em até ~5 s aparece um <b>raio</b> ao lado do ícone da bateria."),
        (2, "Menu, <b>PWR</b> 3 vezes (DEBUG, 12/14), <b>A</b>.",
         "<b>BAT … mV  … mA</b> (mA positivo carregando), <b>NIVEL</b> e <b>MEDIA</b>, "
         "<b>CARREGANDO</b>, a última leitura (<b>RAW … MT … H</b> ou <b>H2</b>, <b>LUX …</b>) e "
         "<b>SONO …</b>, e embaixo <b>A: volta</b> e <b>DESC …</b>. Os números da bateria mudam a "
         "cada 1 s."),
        (3, "Desconecte o cabo, olhando a tela DEBUG.",
         "Em poucos segundos: <b>NAO CARREGANDO</b> e mA negativo."),
        (4, "Clique no <b>A</b>; <b>B longo</b>.", "Volta ao menu e depois à medição; o raio sumiu."),
    ], "A tensão deve ficar entre 3000 e 4300 mV. O nível em % pode oscilar 1 ou 2 pontos: a "
       "média suaviza. Se a última leitura foi com pouca luz (menos de ~10 lux), o modo é H2 com "
       "MT 254.")
    test(st, "T18", "Tela Apoie e QR", "na mão, tela virada para a câmera do celular.", [
        (1, "Menu, <b>PWR</b> 5 vezes (APOIE, 10/14), <b>A</b>.",
         "Página do <b>Pix</b>: QR preto em fundo branco à esquerda, com borda branca, e <b>Pix</b> "
         "embaixo. À direita, a chave em duas linhas (<b>rsendoromulo</b> / <b>@gmail.com</b>), "
         "<b>B: troca</b> e <b>A: volta</b>."),
        (2, "No app do banco, abra <b>Pix › Ler QR code</b> e aponte para a tela, de 5 a 10 cm. Repita "
            "com um <b>segundo banco</b>.",
         "O app abre um Pix para <b>ROMULO F EVANGELISTA</b>, chave <b>rsendoromulo@gmail.com</b>, "
         "cidade ITAPEMA, pedindo o valor. Não conclua (ou use um valor simbólico)."),
        (3, "Clique no <b>B</b>.",
         "QR do Buy Me a Coffee (módulos maiores), com <b>Buy Me a Coffee</b> embaixo."),
        (4, "Aponte a câmera do celular para o QR, a ~15 cm.",
         "O celular reconhece o link <b>buymeacoffee.com/legendaryredfox</b>. Não precisa abrir."),
        (5, "<b>B</b> de novo; depois <b>A</b>.", "Volta ao Pix; o A volta ao menu em APOIE."),
    ], "O QR do Pix é denso (2 px por módulo, é o máximo que cabe na tela). Se o banco não ler, "
       "aumente o brilho (A longo na tela de medição antes de entrar), aproxime e afaste devagar e "
       "anote a distância. Aperte algo a cada poucos segundos para o aparelho não dormir (10 s).")
    test(st, "T19", "Sobre", "mesa.", [
        (1, "No menu, <b>B</b> 1 vez (SOBRE, 11/14), <b>A</b>.",
         "<b>Fotometro M5</b>, <b>v0.8.9</b>, <b>Romulo Fernandes Evangelista</b>, "
         "<b>MIT / CC BY 4.0</b>, <b>github.com/romulofer</b> e <b>/fotometro-m5</b> em duas "
         "linhas, <b>A: volta</b> no canto. Tudo legível, nada cortado na borda."),
        (2, "<b>B</b> clique.", "Nada acontece."),
        (3, "<b>A</b>; depois <b>B longo</b>.", "Volta ao menu (SOBRE) e depois à medição."),
    ])
    test(st, "T20", "Desligar completamente", "mesa. <b>Cabo USB desconectado.</b>", [
        (1, "Segure o <b>PWR</b> por <b>6 s</b>.", "A tela apaga."),
        (2, "Clique no <b>A</b>; clique no <b>B</b>.", "Nada acontece (desligado não é deep sleep)."),
        (3, "Segure o <b>PWR</b> por 2 s.",
         "Liga a frio: valor <b>--</b>, sem MEM. As configurações são as que você deixou."),
        (4, "Com o aparelho desligado (passo 1), ligue o cabo USB e observe por 10 s.",
         "Anote se ele liga sozinho. Esse comportamento é do chip de energia, não do firmware."),
    ])
    test(st, "T21", "DESLIGAR pelo menu", "mesa. <b>Cabo USB desconectado.</b>", [
        (1, "Menu, <b>PWR</b> 2 vezes (DESLIGAR, 13/14).", "Valor à direita: <b>A longo</b>."),
        (2, "Clique no <b>A</b>.", "Nada acontece: o clique não desliga."),
        (3, "<b>A longo</b>.", "A tela apaga. O A e o B não acordam."),
        (4, "Segure o <b>PWR</b> por 2 s.", "Liga a frio, com as configurações de antes."),
    ])
    test(st, "T22", "Consumo em deep sleep", "mesa. <b>Cabo USB desconectado.</b>", [
        (1, "Meça uma vez (A) e deixe o aparelho dormir por <b>pelo menos 10 min</b> (uma noite dá "
            "o valor mais confiável).", "Tela apagada."),
        (2, "Acorde com <b>A</b>. Menu, DEBUG.",
         "<b>SONO … mA … h</b> com o tempo dormido. Anote o valor em mA. <b>DESC</b> mostra os mAh "
         "gastos desde a última carga."),
        (3, "Ligue o cabo USB e espere alguns segundos.", "<b>DESC</b> volta a perto de 0."),
    ], "Uma noite (8 h) a 1 mA gasta 8 mAh, ou cerca de 7% da bateria de 120 mAh. Bem mais do que "
       "isso indica que algo continua ligado durante o sono.")
    test(st, "T23", "Configurações persistem após desligar", "mesa.", [
        (1, "Mude: ISO 800, DOMO, brilho 75%, timeout 20 s, modo abertura (B na medição).",
         "Tela de acordo."),
        (2, "Desligue com <b>PWR 6 s</b> e ligue com <b>PWR 2 s</b>.",
         "Volta com <b>ISO 800</b>, <b>DOMO</b>, brilho 75%, modo abertura (f/-- com CALC ABERT)."),
        (3, "No menu, confira TIMEOUT = 20 s. Volte tudo aos padrões.",
         "ISO 400, PLANO, 50%, 10 s, modo velocidade."),
    ])
    test(st, "T24", "Sensor desligado (opcional)", "mesa. Aparelho desligado (PWR 6 s) para mexer "
         "nos fios.", [
        (1, "Com o aparelho desligado, tire o fio do <b>G26</b> (SDA) do conector. Ligue (PWR 2 s).",
         "Base: <b>SEM SENSOR</b> invertido."),
        (2, "Clique no <b>A</b>.", "Continua <b>SEM SENSOR</b>, sem travar; os botões respondem."),
        (3, "Desligue, recoloque o fio no <b>pino 3 (G26)</b>, ligue e clique no <b>A</b>.",
         "Mede normalmente."),
    ], "Não tire nem recoloque fios com o aparelho ligado: um fio no pino errado do conector pode "
       "travar o boot ou causar curto.")

    test(st, "T25", "Idioma da tela", "na mão.", [
        (1, "Menu, <b>B</b> 8 vezes (IDIOMA, 9/14), <b>A</b>.", "<b>&lt; PORTUGUES &gt;</b>."),
        (2, "<b>A</b> 1 vez.", "O menu passa na hora para inglês: <b>LANGUAGE</b>, "
         "<b>&lt; ENGLISH &gt;</b>, cabeçalho <b>EDIT</b>."),
        (3, "<b>B</b> longo (confirma e sai do menu).",
         "Medição em inglês: <b>FLAT</b> no topo, <b>CALC</b> / <b>SPEED</b> ao lado do resultado."),
        (4, "Espere dormir, acorde com <b>A</b>.", "Continua em inglês (ficou salvo)."),
        (5, "Menu, <b>B</b> 8 vezes (LANGUAGE), <b>A</b>, <b>A</b>, <b>B</b> longo.",
         "Volta para português: <b>PLANO</b>, <b>VELOC</b>."),
    ])

    st.append(P("Na rua (antes de cada versão)", "h1"))
    st += bullets([
        "Teste do sol pleno, ao meio-dia e sem nuvens, com PLANO e com DOMO: f/16 com velocidade "
        "1/ISO (EV100 ≈ 15). Anote a diferença e ajuste a CALIB de cada difusor.",
        "Comparar com um fotômetro de referência em sol, sombra e interior. Anote os três pares de "
        "valores.",
        "Sol direto no sensor nu: o valor não pode ficar preso; se aparecer <b>SAT</b>, anote o EV100.",
    ])
    build(OUT + "/roteiro-de-teste.pdf", "Roteiro de teste", st)


def images():
    """Screen mock-ups as SVG for the README (docs/images/)."""
    import pathlib
    import re
    from reportlab.graphics import renderSVG

    out = pathlib.Path(OUT) / "images"
    out.mkdir(exist_ok=True)
    for name, drawing in [("tela-medicao", screen_reading()), ("tela-ajuste-rapido", screen_quick()),
                          ("tela-menu", screen_menu())]:
        svg = renderSVG.drawToString(drawing)
        # The registered TTF names mean nothing to a browser: use a monospace family.
        svg = re.sub(r"font-family:\s*Mono-Bold", "font-family: DejaVu Sans Mono, monospace; "
                     "font-weight: bold", svg)
        svg = re.sub(r"font-family:\s*Mono", "font-family: DejaVu Sans Mono, monospace", svg)
        (out / f"{name}.svg").write_text(svg, encoding="utf-8")


manual()
roteiro()
images()
print("ok")
