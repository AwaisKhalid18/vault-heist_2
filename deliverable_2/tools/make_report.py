# Builds docs/REPORT.docx from docs/REPORT.md.
#
# This is a documentation helper, not part of the game. Nothing here is compiled, linked or
# shipped, and the submitted program remains C++17 with no STL - the no-STL rule is about
# the data structures the course is marking, and this script does not contain any. The
# Markdown file is the source of truth; the .docx and the .pdf exported from it are what
# gets handed in.
#
#   pip install python-docx
#   py tools/make_report.py docs/REPORT.md docs/Final_Report.docx
#
# Deliberately plain: one standard body face at a standard size, black text only, no
# colour anywhere, because that is what the submission asks for.

import re, sys
from docx import Document
from docx.shared import Pt, Inches, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

SRC, OUT = sys.argv[1], sys.argv[2]
BODY, MONO = "Calibri", "Consolas"
BLACK = RGBColor(0, 0, 0)

doc = Document()

st = doc.styles["Normal"]
st.font.name = BODY
st.font.size = Pt(11)
st.font.color.rgb = BLACK
st._element.rPr.rFonts.set(qn("w:eastAsia"), BODY)
st.paragraph_format.space_after = Pt(6)
st.paragraph_format.space_before = Pt(0)
st.paragraph_format.line_spacing = 1.0

for s in doc.sections:
    s.top_margin = s.bottom_margin = Inches(0.7)
    s.left_margin = s.right_margin = Inches(0.8)

def style_heading(name, size, before, after):
    h = doc.styles[name]
    h.font.name = BODY
    h.font.size = Pt(size)
    h.font.bold = True
    h.font.italic = False
    h.font.color.rgb = BLACK
    h.paragraph_format.space_before = Pt(before)
    h.paragraph_format.space_after = Pt(after)
    h.paragraph_format.keep_with_next = True

style_heading("Title", 16, 0, 2)
style_heading("Heading 1", 13, 10, 4)
style_heading("Heading 2", 12, 9, 3)
style_heading("Heading 3", 11, 7, 3)

INLINE = re.compile(r"(\*\*.+?\*\*|`[^`]+`|\*[^*]+\*)")

def emit(par, text):
    """Write markdown inline spans into a paragraph. Bold and code only; never colour."""
    text = text.replace("—", " - ").replace("–", "-")
    for piece in INLINE.split(text):
        if not piece:
            continue
        if piece.startswith("**") and piece.endswith("**"):
            r = par.add_run(piece[2:-2]); r.bold = True
        elif piece.startswith("`") and piece.endswith("`"):
            r = par.add_run(piece[1:-1]); r.font.name = MONO; r.font.size = Pt(9.5)
        elif piece.startswith("*") and piece.endswith("*") and len(piece) > 2:
            r = par.add_run(piece[1:-1]); r.italic = True
        else:
            r = par.add_run(piece)
        r.font.color.rgb = BLACK

def shade(cell, hexcolour):
    el = OxmlElement("w:shd")
    el.set(qn("w:val"), "clear"); el.set(qn("w:fill"), hexcolour)
    cell._tc.get_or_add_tcPr().append(el)

lines = open(SRC, encoding="utf-8").read().split("\n")
i, buf = 0, []

def flush():
    global buf
    if buf:
        emit(doc.add_paragraph(), " ".join(buf).strip())
        buf = []

while i < len(lines):
    ln = lines[i]

    if ln.startswith("```"):                                   # fenced code
        flush(); i += 1
        code = []
        while i < len(lines) and not lines[i].startswith("```"):
            code.append(lines[i]); i += 1
        p = doc.add_paragraph()
        p.paragraph_format.left_indent = Inches(0.2)
        p.paragraph_format.space_before = Pt(3)
        p.paragraph_format.space_after = Pt(6)
        r = p.add_run("\n".join(code))
        r.font.name = MONO; r.font.size = Pt(8.5); r.font.color.rgb = BLACK
        i += 1; continue

    if ln.startswith("|") and i + 1 < len(lines) and set(lines[i+1].replace("|","").strip()) <= set("-: "):
        flush()
        head = [c.strip() for c in ln.strip().strip("|").split("|")]
        i += 2
        rows = []
        while i < len(lines) and lines[i].startswith("|"):
            rows.append([c.strip() for c in lines[i].strip().strip("|").split("|")]); i += 1
        t = doc.add_table(rows=1, cols=len(head))
        t.style = "Table Grid"
        t.alignment = WD_TABLE_ALIGNMENT.LEFT
        for c, text in zip(t.rows[0].cells, head):
            c.paragraphs[0].paragraph_format.space_after = Pt(2)
            emit(c.paragraphs[0], "**" + text + "**")
            shade(c, "EDEDED")
        for row in rows:
            cells = t.add_row().cells
            for c, text in zip(cells, row):
                c.paragraphs[0].paragraph_format.space_after = Pt(2)
                emit(c.paragraphs[0], text)
        for row in t.rows:
            for c in row.cells:
                for p in c.paragraphs:
                    for r in p.runs:
                        if r.font.name != MONO:
                            r.font.size = Pt(9.5)
                        else:
                            r.font.size = Pt(8.5)
        doc.add_paragraph().paragraph_format.space_after = Pt(0)
        continue

    if ln.strip() == "---":
        flush(); i += 1; continue

    if ln.startswith("### "):
        flush(); emit(doc.add_paragraph(style="Heading 3"), ln[4:]); i += 1; continue
    if ln.startswith("## "):
        flush(); emit(doc.add_paragraph(style="Heading 2"), ln[3:]); i += 1; continue
    if ln.startswith("# "):
        flush(); emit(doc.add_paragraph(style="Title"), ln[2:]); i += 1; continue

    if ln.startswith("- "):
        flush()
        item = [ln[2:]]
        i += 1
        while i < len(lines) and lines[i].startswith("  ") and lines[i].strip():
            item.append(lines[i].strip()); i += 1
        p = doc.add_paragraph(style="List Bullet")
        p.paragraph_format.space_after = Pt(3)
        p.paragraph_format.left_indent = Inches(0.28)
        emit(p, " ".join(item))
        continue

    if not ln.strip():
        flush(); i += 1; continue

    buf.append(ln.strip()); i += 1

flush()
doc.save(OUT)
print("wrote", OUT)
