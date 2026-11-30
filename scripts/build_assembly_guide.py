# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
"""Builds docs/montagem-protoboard.pdf: a child-friendly breadboard assembly guide.

Every illustration is SVG generated here, so the guide can be rebuilt after any
change. Needs Google Chrome (headless print to PDF).

    python3 scripts/build_assembly_guide.py
"""

import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT_PDF = ROOT / "docs" / "montagem-protoboard.pdf"

# Wire colours of the M5Stack Grove cable.
RED, BLACK, YELLOW, WHITE, BLUE = "#d62828", "#222222", "#f2c200", "#ffffff", "#1d70b8"

# ---------------------------------------------------------------- drawings ----

HOLE = 32          # hole pitch in the drawing
BB_X, BB_Y = 185, 150  # breadboard top-left
COLS = 18          # numbered strips drawn (1..18)
ROWS = "abcde"     # only the top half is used


def hole_xy(strip, row):
    """Centre of hole (strip 1..COLS, row letter)."""
    x = BB_X + 30 + (strip - 1) * HOLE
    y = BB_Y + 40 + ROWS.index(row) * HOLE
    return x, y


def breadboard(highlight_strips=()):
    w = 30 + COLS * HOLE + 10
    h = 40 + len(ROWS) * HOLE + 20
    s = [f'<rect x="{BB_X}" y="{BB_Y}" width="{w}" height="{h}" rx="10" '
         f'fill="#f4f1ea" stroke="#b9b2a3" stroke-width="3"/>']
    for strip in range(1, COLS + 1):
        x, _ = hole_xy(strip, "a")
        if strip in highlight_strips:
            y0 = hole_xy(strip, "a")[1] - 11
            s.append(f'<rect x="{x - 14}" y="{y0 + 4}" width="28" height="{len(ROWS) * HOLE - 8}" '
                     f'rx="6" fill="#ffe08a" opacity="0.8"/>')
        if strip % 5 == 0 or strip == 1:
            s.append(f'<text x="{x}" y="{BB_Y + 22}" font-size="14" text-anchor="middle" '
                     f'fill="#6b6457">{strip}</text>')
        # Numbers again under the board: the sensor hides the top ones.
        if strip % 5 == 0 or strip == 1 or strip in highlight_strips:
            s.append(f'<text x="{x}" y="{BB_Y + h - 4}" font-size="13" text-anchor="middle" '
                     f'fill="#6b6457" font-weight="bold">{strip}</text>')
        for row in ROWS:
            hx, hy = hole_xy(strip, row)
            s.append(f'<rect x="{hx - 4}" y="{hy - 4}" width="8" height="8" rx="1.5" fill="#5b5446"/>')
    for row in ROWS:
        _, hy = hole_xy(1, row)
        s.append(f'<text x="{BB_X + 12}" y="{hy + 5}" font-size="14" text-anchor="middle" '
                 f'fill="#6b6457">{row}</text>')
    return "\n".join(s)


PINS = ["VCC", "GND", "SCL", "SDA", "ADDR"]
MODULE_STRIP = 10  # VCC goes in strip 10, then GND 11, SCL 12, SDA 13, ADDR 14


def module(show=True):
    if not show:
        return ""
    x0, ya = hole_xy(MODULE_STRIP, "a")
    left = x0 - 20
    width = HOLE * 4 + 40
    top = ya - 130
    s = [f'<rect x="{left}" y="{top}" width="{width}" height="112" rx="6" fill="#1f5fae" '
         f'stroke="#123a6b" stroke-width="3"/>',
         # light sensor (the small black chip) and its label
         f'<rect x="{left + width / 2 - 16}" y="{top + 18}" width="32" height="22" rx="3" fill="#111"/>',
         f'<rect x="{left + width / 2 - 6}" y="{top + 24}" width="12" height="10" fill="#444"/>',
         f'<text x="{left + width / 2}" y="{top + 58}" font-size="13" fill="#fff" '
         f'text-anchor="middle" font-weight="bold">GY-302</text>']
    for i, name in enumerate(PINS):
        px, _ = hole_xy(MODULE_STRIP + i, "a")
        s.append(f'<text x="{px}" y="{top + (86 if i % 2 == 0 else 101)}" font-size="12" fill="#fff" '
                 f'text-anchor="middle" font-weight="bold">{name}</text>')
        s.append(f'<rect x="{px - 3}" y="{top + 106}" width="6" height="{ya - top - 106 + 3}" fill="#c9a227"/>')
    return "\n".join(s)


def stick():
    """M5StickC Plus seen from the front, with the Grove port at the bottom."""
    return """
<g>
  <rect x="40" y="70" width="120" height="250" rx="22" fill="#e8592a" stroke="#a83a14" stroke-width="4"/>
  <rect x="58" y="92" width="84" height="140" rx="6" fill="#0b0b0b"/>
  <text x="100" y="150" font-size="13" fill="#07e000" text-anchor="middle" font-family="monospace">1/125</text>
  <text x="100" y="172" font-size="10" fill="#03a000" text-anchor="middle" font-family="monospace">ISO 400</text>
  <circle cx="100" cy="272" r="18" fill="#d9d9d9" stroke="#999" stroke-width="2"/>
  <text x="100" y="277" font-size="14" text-anchor="middle" font-weight="bold">A</text>
  <rect x="160" y="140" width="8" height="40" rx="3" fill="#bbb"/>
  <text x="178" y="165" font-size="12" fill="#555">B</text>
  <rect x="76" y="320" width="48" height="16" rx="3" fill="#f5f5f5" stroke="#888" stroke-width="2"/>
  <text x="72" y="333" font-size="12" text-anchor="end" fill="#555">Grove</text>
</g>"""


# Each wire: colour, label, target strip, target row.
WIRES = {
    "black": (BLACK, "GND", MODULE_STRIP + 1, "c"),
    "red": (RED, "5V", MODULE_STRIP, "c"),
    "yellow": (YELLOW, "G32", MODULE_STRIP + 3, "c"),
    "white": (WHITE, "G33", MODULE_STRIP + 2, "c"),
}
CABLE_ORDER = ["black", "red", "yellow", "white"]  # left to right at the Grove plug


def wire(name, emphasis):
    colour, _, strip, row = WIRES[name]
    i = CABLE_ORDER.index(name)
    sx, sy = 86 + i * 9, 336
    tx, ty = hole_xy(strip, row)
    width = 9 if emphasis else 6
    mid_y = 430 + i * 16
    path = (f"M{sx},{sy} C{sx},{mid_y} {tx - 60},{mid_y} {tx},{ty + 70} L{tx},{ty}")
    s = []
    if colour == WHITE:
        s.append(f'<path d="{path}" fill="none" stroke="#777" stroke-width="{width + 3}" '
                 f'stroke-linecap="round"/>')
    s.append(f'<path d="{path}" fill="none" stroke="{colour}" stroke-width="{width}" '
             f'stroke-linecap="round"/>')
    s.append(f'<circle cx="{tx}" cy="{ty}" r="7" fill="{colour}" stroke="#333" stroke-width="2"/>')
    if emphasis:
        s.append(arrow_to(tx, ty))
    return "\n".join(s)


def jumper(emphasis):
    x1, y1 = hole_xy(MODULE_STRIP + 4, "e")
    x2, y2 = hole_xy(MODULE_STRIP + 1, "e")
    path = f"M{x1},{y1} C{x1},{y1 + 70} {x2},{y2 + 70} {x2},{y2}"
    w = 9 if emphasis else 6
    s = [f'<path d="{path}" fill="none" stroke="{BLUE}" stroke-width="{w}" stroke-linecap="round"/>',
         f'<circle cx="{x1}" cy="{y1}" r="7" fill="{BLUE}" stroke="#333" stroke-width="2"/>',
         f'<circle cx="{x2}" cy="{y2}" r="7" fill="{BLUE}" stroke="#333" stroke-width="2"/>']
    if emphasis:
        s.append(arrow_to(x1, y1))
        s.append(arrow_to(x2, y2))
    return "\n".join(s)


def arrow_to(x, y):
    return (f'<g><circle cx="{x}" cy="{y}" r="16" fill="none" stroke="#ff2d95" stroke-width="4"/>'
            f'</g>')


def scene(module_on=True, wires=(), new=None, jumper_on=False, highlight=(), stick_on=True,
          height=440):
    parts = [breadboard(highlight), module(module_on)]
    if stick_on:
        parts.append(stick())
    for w in wires:
        parts.append(wire(w, w == new))
    if jumper_on:
        parts.append(jumper(new == "jumper"))
    body = "\n".join(parts)
    return (f'<svg viewBox="25 40 790 {height}" xmlns="http://www.w3.org/2000/svg" '
            f'font-family="DejaVu Sans, sans-serif">{body}</svg>')


def connected_strip_demo():
    """Shows that the 5 holes of a numbered strip are joined underneath."""
    parts = [breadboard(highlight_strips=(7,))]
    x, y = hole_xy(7, "a")
    _, y2 = hole_xy(7, "e")
    parts.append(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y2}" stroke="#ff2d95" stroke-width="5"/>')
    parts.append(f'<text x="{x + 30}" y="{y2 + 60}" font-size="20" fill="#c2185b">'
                 f'Os 5 furinhos da fileira 7 estão ligados por baixo!</text>')
    return (f'<svg viewBox="170 130 640 330" xmlns="http://www.w3.org/2000/svg" '
            f'font-family="DejaVu Sans, sans-serif">{"".join(parts)}</svg>')


def item_svg(kind):
    """Small pictures for the parts list."""
    if kind == "stick":
        return ('<svg viewBox="0 40 220 330" xmlns="http://www.w3.org/2000/svg" '
                f'font-family="DejaVu Sans, sans-serif">{stick()}</svg>')
    if kind == "module":
        return ('<svg viewBox="470 10 210 150" xmlns="http://www.w3.org/2000/svg" '
                f'font-family="DejaVu Sans, sans-serif">{module()}</svg>')
    if kind == "board":
        return ('<svg viewBox="175 140 640 240" xmlns="http://www.w3.org/2000/svg" '
                f'font-family="DejaVu Sans, sans-serif">{breadboard()}</svg>')
    if kind == "cable":
        lines = []
        for i, c in enumerate([BLACK, RED, YELLOW, WHITE]):
            y = 30 + i * 18
            if c == WHITE:
                lines.append(f'<line x1="60" y1="{y}" x2="200" y2="{y}" stroke="#777" stroke-width="10"/>')
            lines.append(f'<line x1="60" y1="{y}" x2="200" y2="{y}" stroke="{c}" stroke-width="7"/>')
            lines.append(f'<rect x="200" y="{y - 5}" width="22" height="10" fill="#333"/>')
            lines.append(f'<rect x="222" y="{y - 2}" width="14" height="4" fill="#c9a227"/>')
        lines.append('<rect x="20" y="18" width="40" height="78" rx="5" fill="#f5f5f5" stroke="#888" stroke-width="3"/>')
        return f'<svg viewBox="0 0 250 115" xmlns="http://www.w3.org/2000/svg">{"".join(lines)}</svg>'
    if kind == "jumper":
        return ('<svg viewBox="0 0 250 80" xmlns="http://www.w3.org/2000/svg">'
                f'<path d="M30,50 C60,0 190,0 220,50" fill="none" stroke="{BLUE}" stroke-width="8"/>'
                '<rect x="22" y="48" width="16" height="14" fill="#333"/><rect x="212" y="48" width="16" height="14" fill="#333"/>'
                '<rect x="27" y="62" width="6" height="10" fill="#c9a227"/><rect x="217" y="62" width="6" height="10" fill="#c9a227"/></svg>')
    if kind == "usb":
        return ('<svg viewBox="0 0 250 80" xmlns="http://www.w3.org/2000/svg">'
                '<path d="M40,40 C100,10 150,70 210,40" fill="none" stroke="#444" stroke-width="9"/>'
                '<rect x="10" y="28" width="34" height="24" rx="4" fill="#999"/>'
                '<rect x="206" y="30" width="30" height="20" rx="6" fill="#999"/></svg>')
    raise ValueError(kind)


# ------------------------------------------------------------------- text ----

ALL_WIRES = ["black", "red", "yellow", "white"]


def page(title, body, step=None):
    badge = f'<div class="badge">Passo {step}</div>' if step else ""
    return f'<section class="page">{badge}<h2>{title}</h2>{body}</section>'


def tip(text, kind="tip"):
    return f'<div class="{kind}">{text}</div>'


def build_html():
    pages = []

    pages.append(f'''
<section class="page cover">
  <h1>Vamos montar o<br/><span>Fotômetro M5</span>!</h1>
  <p class="sub">Um medidor de luz para fotografia, montado numa protoboard.<br/>
     Sem solda nos fios: é só encaixar!</p>
  <div class="figure">{scene(wires=ALL_WIRES, jumper_on=True)}</div>
  <p class="adult">👋 Faça junto com um adulto.</p>
</section>''')

    parts = [
        ("stick", "1 M5StickC Plus", "O “cérebro” com a telinha."),
        ("module", "1 sensor de luz GY-302", "A plaquinha azul que enxerga a luz. Ela já precisa ter os 5 pininhos dourados."),
        ("board", "1 protoboard", "A placa branca cheia de furinhos."),
        ("cable", "1 cabo Grove com pontas macho", "De um lado, um plugue branco; do outro, 4 fios com pontas de metal."),
        ("jumper", "1 fio jumper macho-macho", "Um fio curtinho, de qualquer cor (aqui ele é azul)."),
        ("usb", "1 cabo USB-C", "Para ligar o Stick no computador."),
    ]
    cards = "".join(f'<div class="card"><div class="pic">{item_svg(k)}</div>'
                    f'<div><b>{name}</b><br/>{desc}</div></div>' for k, name, desc in parts)
    pages.append(page("Do que você precisa", f'<div class="cards">{cards}</div>' + tip(
        "<b>Adulto:</b> este guia liga o sensor na <b>porta Grove</b> (G32/G33, 5 V). O firmware "
        "também aceita o <b>conector do HAT</b> (SDA G26, SCL G0, 3V3; veja a seção 11 do manual de "
        "uso). Não é preciso mudar nada: ele procura o sensor sozinho ao ligar.",
        "warn")))

    pages.append(page("Regras de ouro", '''
<ol class="rules">
  <li><b>Sempre com um adulto por perto.</b></li>
  <li><b>Tudo desligado enquanto monta:</b> o cabo USB fica longe do Stick até o passo 8.</li>
  <li>Encaixe os fios <b>devagar e com firmeza</b>. Se não entrar, não force: peça ajuda.</li>
  <li>Peças pequenas não vão na boca. 🙂</li>
  <li>Se algo esquentar, cheirar a queimado ou fizer barulho: <b>tire o cabo USB na hora</b> e chame o adulto.</li>
</ol>''' + tip("Seu sensor veio com os pininhos soltos, num saquinho? Então ele precisa de "
               "<b>solda</b> antes de começar. Isso é trabalho para o adulto: o ferro de solda é muito "
               "quente.", "warn")))

    pages.append(page("Conhecendo a protoboard", f'''
<p>Olhe os números em cima da protoboard. Cada número é uma <b>fileira</b>:
uma colunazinha de 5 furinhos, de <b>a</b> até <b>e</b>.</p>
<div class="figure small">{connected_strip_demo()}</div>
<p>Os furinhos da mesma fileira são <b>ligados por baixo</b>, como se fossem um só.
Por isso, quando dois pininhos estão na mesma fileira, eles “conversam”.</p>
''' + tip("Nós vamos usar só as fileiras <b>10, 11, 12, 13 e 14</b>. Ache essas fileiras agora "
          "e marque com o dedo!")))

    pages.append(page("Encaixe o sensor", f'''
<p>Encaixe os 5 pininhos do <b>GY-302</b> na linha <b>a</b>, nas fileiras <b>10 a 14</b>,
com o chip preto virado para cima (para ele enxergar a luz).</p>
<div class="figure">{scene(stick_on=False, highlight=(10, 11, 12, 13, 14))}</div>
<table class="pins"><tr><th>Pino</th><td>VCC</td><td>GND</td><td>SCL</td><td>SDA</td><td>ADDR</td></tr>
<tr><th>Fileira</th><td>10</td><td>11</td><td>12</td><td>13</td><td>14</td></tr></table>
''' + tip("Leia os nomes escritos na plaquinha. Se a ordem do seu sensor for diferente, "
          "anote em qual fileira ficou cada nome e use a <b>sua</b> anotação nos próximos passos.",
          "warn"), step=1))

    steps = [
        ("black", "O fio preto", "GND", 11,
         "O fio <b>preto</b> é o <b>GND</b>, o “terra”. Ele vai na fileira do pino <b>GND</b>."),
        ("red", "O fio vermelho", "VCC", 10,
         "O fio <b>vermelho</b> leva a energia (<b>5 V</b>). Ele vai na fileira do pino <b>VCC</b>."),
        ("yellow", "O fio amarelo", "SDA", 13,
         "O fio <b>amarelo</b> (G32) carrega as mensagens. Ele vai na fileira do pino <b>SDA</b>."),
        ("white", "O fio branco", "SCL", 12,
         "O fio <b>branco</b> (G33) é o “relógio” da conversa. Ele vai na fileira do pino <b>SCL</b>."),
    ]
    done = []
    for i, (w, title, pin, strip, text) in enumerate(steps):
        done.append(w)
        pages.append(page(title, f'''
<p>{text}</p>
<p class="big">Encaixe a ponta no furinho <b>c{strip}</b> (fileira {strip}, linha c).</p>
<div class="figure">{scene(wires=list(done), new=w, highlight=(strip,))}</div>
''' + (tip("O plugue branco do cabo <b>ainda não</b> vai no Stick. Só os fios na protoboard!")
       if i == 0 else ""), step=i + 2))

    pages.append(page("O fio curtinho (ADDR no GND)", f'''
<p>O pino <b>ADDR</b> escolhe o “nome” do sensor. Ligando ele no <b>GND</b>, o Stick sabe
exatamente quem chamar.</p>
<p class="big">Uma ponta do fio azul no furinho <b>e14</b>, a outra no <b>e11</b>.</p>
<div class="figure">{scene(wires=ALL_WIRES, jumper_on=True, new="jumper", highlight=(11, 14))}</div>
''', step=6))

    rows = [
        ("⬛ Preto", "GND", "11"), ("🟥 Vermelho", "VCC", "10"), ("⬜ Branco", "SCL", "12"),
        ("🟨 Amarelo", "SDA", "13"), ("🟦 Azul (curtinho)", "ADDR → GND", "14 → 11"),
    ]
    table = "".join(f'<tr><td class="box">☐</td><td>{a}</td><td>{b}</td><td>{c}</td></tr>'
                    for a, b, c in rows)
    pages.append(page("Hora de conferir!", f'''
<p>Confira cada fio com o adulto e marque a caixinha:</p>
<table class="check"><tr><th></th><th>Fio</th><th>Pino do sensor</th><th>Fileira</th></tr>{table}</table>
''' + tip("Os cabos da M5Stack usam estas cores: preto = GND, vermelho = 5V, amarelo = G32, "
          "branco = G33. <b>Adulto:</b> se o seu cabo tiver outras cores, siga a posição dos pinos "
          "na porta Grove do Stick (GND, 5V, G32, G33) e confira com o multímetro.", "warn")
        + tip("Nunca deixe o fio <b>vermelho</b> encostar no <b>SDA</b> ou no <b>SCL</b>.", "warn"),
        step=7))

    pages.append(page("Ligue no Stick", f'''
<ol class="rules">
  <li>Encaixe o <b>plugue branco</b> do cabo na <b>porta Grove</b>, embaixo do Stick. Ele só entra de um jeito: não force.</li>
  <li>Agora sim, ligue o <b>cabo USB-C</b> no Stick e no computador (ou num carregador).</li>
  <li>Se a tela não acender, aperte o botão do lado esquerdo (o <b>PWR</b>) por 2 segundos.</li>
  <li>Aperte o botão grande <b>A</b>, na frente: o Stick mede a luz! ✨</li>
</ol>
<div class="figure">{scene(wires=ALL_WIRES, jumper_on=True)}</div>
''', step=8))

    pages.append(page("Brincando de medir a luz", '''
<div class="cards two">
  <div class="card"><div class="emoji">🔦</div><div><b>Luz forte</b><br/>Aponte uma lanterna para o sensor e aperte <b>A</b>. O número do EV <b>sobe</b>.</div></div>
  <div class="card"><div class="emoji">✋</div><div><b>No escuro</b><br/>Tampe o sensor com a mão e aperte <b>A</b>. Aparece <b>UNDER</b>: luz de menos!</div></div>
  <div class="card"><div class="emoji">☀️</div><div><b>Sol</b><br/>No sol, o EV fica perto de <b>15</b>. É o “teste do sol pleno” dos fotógrafos.</div></div>
  <div class="card"><div class="emoji">😴</div><div><b>Soneca</b><br/>Sem apertar nada por 10 segundos, o Stick dorme. Aperte <b>A</b> para acordar.</div></div>
</div>''', step=9))

    pages.append(page("Deu problema?", '''
<table class="trouble">
<tr><th>O que aparece</th><th>O que fazer</th></tr>
<tr><td><b>SEM SENSOR</b></td><td>Algum fio solto ou trocado. Tire o USB, confira o passo 7 e empurre cada fio até o fim.
Confira se o amarelo está no <b>SDA</b> e o branco no <b>SCL</b> (trocar os dois é o erro mais comum).</td></tr>
<tr><td>Tela apagada</td><td>Aperte o <b>PWR</b> por 2 segundos ou aperte <b>A</b> (ele pode estar dormindo).</td></tr>
<tr><td>O número não muda</td><td>Aperte <b>A</b> de novo: a medida fica “congelada” até a próxima.</td></tr>
<tr><td>Algo esquentou</td><td><b>Tire o USB na hora</b> e chame o adulto. Confira o fio vermelho.</td></tr>
</table>
<p class="end">Parabéns! Você montou um fotômetro de verdade. 📷</p>
<p class="credits">Fotômetro M5 — Rômulo Fernandes Evangelista · https://github.com/romulofer/fotometro-m5<br/>
Este guia está sob a licença CC BY 4.0.</p>'''))

    css = """
@page { size: A4; margin: 14mm; }
body { font-family: 'DejaVu Sans', sans-serif; color: #222; }
.page { page-break-after: always; position: relative; }
.page:last-child { page-break-after: auto; }
h1 { font-size: 40pt; text-align: center; margin: 20mm 0 6mm; line-height: 1.15; }
h1 span { color: #e8592a; }
h2 { font-size: 26pt; margin: 4mm 0 5mm; color: #1f5fae; }
p { font-size: 16pt; line-height: 1.45; }
.sub { text-align: center; font-size: 17pt; }
.adult { text-align: center; font-size: 20pt; font-weight: bold; margin-top: 8mm; }
.big { font-size: 19pt; background: #fff6d6; padding: 3mm 5mm; border-radius: 4mm; }
.badge { display: inline-block; background: #e8592a; color: #fff; font-size: 16pt;
         font-weight: bold; padding: 2mm 6mm; border-radius: 10mm; }
.figure { margin: 6mm 0; }
.figure svg { width: 100%; height: auto; }
.figure.small svg { width: 85%; display: block; margin: 0 auto; }
.tip, .warn { font-size: 15pt; padding: 4mm 6mm; border-radius: 4mm; margin: 5mm 0; line-height: 1.4; }
.tip { background: #e6f3ff; border-left: 6px solid #1d70b8; }
.tip::before { content: "💡 "; }
.warn { background: #fff0e6; border-left: 6px solid #e8592a; }
.warn::before { content: "⚠️ "; }
.cards { display: grid; grid-template-columns: 1fr 1fr; gap: 5mm; }
.card { display: flex; gap: 4mm; align-items: center; border: 2px solid #ddd; border-radius: 4mm;
        padding: 3mm; font-size: 13.5pt; line-height: 1.35; }
.card .pic { flex: 0 0 34mm; }
.card .pic svg { width: 34mm; height: 30mm; }
.cards.two .card { font-size: 15pt; }
.emoji { font-size: 34pt; flex: 0 0 18mm; text-align: center; }
.rules li { font-size: 16pt; line-height: 1.5; margin-bottom: 3mm; }
table { border-collapse: collapse; width: 100%; font-size: 15pt; margin: 4mm 0; }
th, td { border: 2px solid #ccc; padding: 3mm; text-align: center; }
th { background: #eef3fb; }
.trouble td { text-align: left; vertical-align: top; }
.box { font-size: 22pt; width: 12mm; }
.end { text-align: center; font-size: 22pt; font-weight: bold; margin-top: 10mm; }
.credits { text-align: center; font-size: 11pt; color: #666; margin-top: 10mm; }
"""
    return f'<!doctype html><html lang="pt-BR"><head><meta charset="utf-8"><style>{css}</style>' \
           f'<title>Montagem do Fotômetro M5</title></head><body>{"".join(pages)}</body></html>'


def main():
    chrome = shutil.which("google-chrome") or shutil.which("chromium") or shutil.which("chromium-browser")
    if not chrome:
        sys.exit("Google Chrome/Chromium not found")
    with tempfile.TemporaryDirectory() as tmp:
        html = pathlib.Path(tmp) / "guia.html"
        html.write_text(build_html(), encoding="utf-8")
        subprocess.run([chrome, "--headless", "--disable-gpu", "--no-pdf-header-footer",
                        f"--user-data-dir={tmp}/profile", f"--print-to-pdf={OUT_PDF}",
                        html.as_uri()], check=True, capture_output=True)
    print(OUT_PDF)


if __name__ == "__main__":
    main()
