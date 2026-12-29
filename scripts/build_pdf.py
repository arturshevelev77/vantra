"""Собирает docs/Vantra-Files-Guide.pdf из markdown-документов репозитория.

Запуск из корня репозитория: python3 scripts/build_pdf.py
Нужны: reportlab, шрифты Liberation (поддерживают кириллицу).
"""
import os
import re

from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.lib.fonts import addMapping
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (PageBreak, Paragraph, Preformatted,
                                SimpleDocTemplate, Spacer, Table, TableStyle)

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "docs", "Vantra-Files-Guide.pdf")
SOURCES = ["AGENTS.md", "docs/ARCHITECTURE.md", "docs/FILES.md",
           "docs/TASKS.md", "TODO.md"]

FD = "/usr/share/fonts/liberation/"
pdfmetrics.registerFont(TTFont("Sans", FD + "LiberationSans-Regular.ttf"))
pdfmetrics.registerFont(TTFont("Sans-Bold", FD + "LiberationSans-Bold.ttf"))
pdfmetrics.registerFont(TTFont("Sans-Italic", FD + "LiberationSans-Italic.ttf"))
pdfmetrics.registerFont(TTFont("Sans-BoldItalic", FD + "LiberationSans-BoldItalic.ttf"))
pdfmetrics.registerFont(TTFont("Mono", FD + "LiberationMono-Regular.ttf"))
addMapping("Sans", 0, 0, "Sans")
addMapping("Sans", 1, 0, "Sans-Bold")
addMapping("Sans", 0, 1, "Sans-Italic")
addMapping("Sans", 1, 1, "Sans-BoldItalic")

BODY = ParagraphStyle("body", fontName="Sans", fontSize=9.5, leading=13, spaceAfter=4)
BULLET = ParagraphStyle("bullet", parent=BODY, leftIndent=12, bulletIndent=2)
CELL = ParagraphStyle("cell", fontName="Sans", fontSize=8, leading=10)
CELL_HEAD = ParagraphStyle("cellhead", parent=CELL, fontName="Sans-Bold")
CODE = ParagraphStyle("code", fontName="Mono", fontSize=8, leading=10)
HEADS = {
    1: ParagraphStyle("h1", fontName="Sans-Bold", fontSize=18, leading=22, spaceBefore=6, spaceAfter=8),
    2: ParagraphStyle("h2", fontName="Sans-Bold", fontSize=14, leading=18, spaceBefore=10, spaceAfter=6),
    3: ParagraphStyle("h3", fontName="Sans-Bold", fontSize=11.5, leading=15, spaceBefore=8, spaceAfter=4),
}


def inline(text):
    text = text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
    text = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", text)
    text = re.sub(r"`([^`]+)`", r'<font name="Mono">\1</font>', text)
    return text


def parse_table(rows, width):
    cells = [[c.strip() for c in row.strip().strip("|").split("|")] for row in rows]
    ncols = max(len(r) for r in cells)
    data = []
    for ri, row in enumerate(cells):
        row = row + [""] * (ncols - len(row))
        style = CELL_HEAD if ri == 0 else CELL
        data.append([Paragraph(inline(c), style) for c in row])
    col_w = width / ncols
    table = Table(data, colWidths=[col_w] * ncols, repeatRows=1)
    table.setStyle(TableStyle([
        ("GRID", (0, 0), (-1, -1), 0.4, colors.grey),
        ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#e8eef5")),
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("LEFTPADDING", (0, 0), (-1, -1), 3),
        ("RIGHTPADDING", (0, 0), (-1, -1), 3),
    ]))
    return table


def markdown_to_flowables(text, width):
    flow = []
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        line = lines[i].rstrip()
        stripped = line.strip()
        if stripped.startswith("```"):
            code = []
            i += 1
            while i < len(lines) and not lines[i].strip().startswith("```"):
                code.append(lines[i])
                i += 1
            flow.append(Preformatted("\n".join(code), CODE))
            flow.append(Spacer(1, 4))
        elif stripped.startswith("#"):
            level = len(stripped) - len(stripped.lstrip("#"))
            level = min(max(level, 1), 3)
            flow.append(Paragraph(inline(stripped[level:].strip()), HEADS[level]))
        elif stripped.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].strip().startswith("|"):
                if not re.match(r"^\|[-\s|:]+\|$", lines[i].strip()):
                    rows.append(lines[i])
                i += 1
            flow.append(parse_table(rows, width))
            flow.append(Spacer(1, 6))
            continue
        elif re.match(r"^[-*] ", stripped):
            flow.append(Paragraph(inline(stripped[2:]), BULLET, bulletText="•"))
        elif re.match(r"^\d+\. ", stripped):
            num = stripped.split(".", 1)[0]
            flow.append(Paragraph(inline(stripped.split(" ", 1)[1]), BULLET, bulletText=num + "."))
        elif stripped:
            flow.append(Paragraph(inline(stripped), BODY))
        i += 1
    return flow


def footer(canvas, doc):
    canvas.saveState()
    canvas.setFont("Sans", 8)
    canvas.setFillColor(colors.grey)
    canvas.drawRightString(A4[0] - 15 * mm, 10 * mm, "Vantra · стр. %d" % doc.page)
    canvas.restoreState()


def main():
    story = [
        Paragraph(inline("Vantra: описание файлов"), HEADS[1]),
        Paragraph(inline("Собрано из документов репозитория. Источник истины — файлы в .md, "
                         "этот PDF нужно пересобирать после правок."), BODY),
        Spacer(1, 6),
    ]
    for idx, rel in enumerate(SOURCES):
        path = os.path.join(ROOT, rel)
        if not os.path.exists(path):
            continue
        if idx > 0:
            story.append(PageBreak())
        with open(path, encoding="utf-8") as f:
            story.extend(markdown_to_flowables(f.read(), A4[0] - 40 * mm))
    doc = SimpleDocTemplate(OUT, pagesize=A4, leftMargin=20 * mm, rightMargin=20 * mm,
                            topMargin=18 * mm, bottomMargin=20 * mm,
                            title="Vantra: описание файлов", author="Vantra")
    doc.build(story, onFirstPage=footer, onLaterPages=footer)
    print("written", OUT)


if __name__ == "__main__":
    main()
