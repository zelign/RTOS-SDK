#!/usr/bin/env python3
"""Build the RTOS-SDK HTML Help (CHM) manual."""

from __future__ import annotations

import html
import re
import shutil
import subprocess
from pathlib import Path

import markdown

ROOT = Path(__file__).resolve().parent
SRC = ROOT / "src"
OUT = ROOT / "html"
CHM = "RTOS-SDK.chm"
CHM_PATH = ROOT.parent / CHM

PAGES = [
    ("index.md", "Title and Abstract"),
    ("01_introduction.md", "1. Introduction"),
    ("02_architecture.md", "2. System Architecture"),
    ("03_build_workflow.md", "3. Build and Configuration"),
    ("04_board_soc.md", "4. Board and SoC Support"),
    ("05_device_drivers.md", "5. Device Model and Drivers"),
    ("06_kernels_posix.md", "6. Kernels and POSIX"),
    ("07_usb_filesystems_settings.md", "7. USB, Filesystems, Settings"),
    ("08_tools_validation.md", "8. Tools and Validation"),
    ("09_porting.md", "9. Porting Guide"),
    ("10_api_reference.md", "10. API Reference"),
    ("11_references.md", "11. References"),
]

CSS = """
body { font-family: "DejaVu Serif", Georgia, serif; color:#1f2933;
       max-width: 980px; margin: 0 auto; padding: 28px 36px; line-height: 1.55; }
h1 { font-size: 30px; border-bottom: 2px solid #2563eb; padding-bottom: 8px; }
h2 { font-size: 22px; margin-top: 30px; color:#1e3a8a; }
h3 { font-size: 18px; margin-top: 22px; color:#1f2933; }
p, li { font-size: 15px; text-align: justify; }
code, pre { font-family: "DejaVu Sans Mono", monospace; font-size: 13px; }
code { background:#f3f4f6; padding:1px 4px; border-radius:3px; }
pre { background:#f8fafc; border:1px solid #cbd5e1; padding:12px;
      overflow:auto; line-height:1.35; }
table { border-collapse: collapse; width:100%; margin:14px 0; font-size:14px; }
th, td { border:1px solid #cbd5e1; padding:6px 8px; vertical-align:top; }
th { background:#e2e8f0; }
img { max-width: 100%; display:block; margin:18px auto 6px; }
.caption { text-align:center; font-size:13px; color:#475569; margin-bottom:18px; }
.nav { border-top:1px solid #cbd5e1; margin-top:34px; padding-top:10px;
       font-size:13px; color:#475569; }
.note { background:#eff6ff; border-left:4px solid #2563eb; padding:10px 14px; }
"""

TEMPLATE = """<!DOCTYPE html>
<html><head><meta charset="utf-8"><title>{title}</title>
<link rel="stylesheet" href="style.css"></head>
<body>
{nav_top}
{body}
<div class="nav">{nav_bottom}</div>
</body></html>
"""


def slug(text: str) -> str:
    s = re.sub(r"[^\w\s-]", "", text.strip().lower())
    return re.sub(r"[-\s]+", "-", s).strip("-")


def nav(index: int) -> str:
    prev_link = ""
    next_link = ""
    if index > 0:
        prev_link = f'<a href="{PAGES[index-1][0].replace(".md", ".html")}">&larr; Previous</a>'
    if index + 1 < len(PAGES):
        next_link = f'<a href="{PAGES[index+1][0].replace(".md", ".html")}">Next &rarr;</a>'
    return f'<div class="nav">{prev_link} &nbsp; {next_link}</div>'


def convert() -> list[tuple[str, str, list[str]]]:
    OUT.mkdir(exist_ok=True)
    (OUT / "style.css").write_text(CSS, encoding="utf-8")
    if (ROOT / "figures").exists():
        shutil.copytree(ROOT / "figures", OUT / "figures", dirs_exist_ok=True)

    toc_entries: list[tuple[str, str, list[str]]] = []
    for i, (md_name, label) in enumerate(PAGES):
        text = (SRC / md_name).read_text(encoding="utf-8")
        body = markdown.markdown(text, extensions=["tables", "fenced_code",
                                                   "toc", "sane_lists"])
        title = label
        m = re.search(r"^#\s+(.+)$", text, re.M)
        if m:
            title = m.group(1).strip()
        out_name = md_name.replace(".md", ".html")
        page = TEMPLATE.format(title=html.escape(title), body=body,
                               nav_top=nav(i), nav_bottom=nav(i))
        (OUT / out_name).write_text(page, encoding="utf-8")
        anchors = [slug(h) for h in re.findall(r"^##\s+(.+)$", text, re.M)]
        toc_entries.append((out_name, title, anchors))
    return toc_entries


def write_hhc(entries: list[tuple[str, str, list[str]]]) -> None:
    lines = ['<!DOCTYPE HTML PUBLIC "-//IETF//DTD HTML//EN">',
             '<HTML><HEAD><meta name="GENERATOR" content="RTOS-SDK">',
             '</HEAD><BODY>',
             '<OBJECT type="text/site properties"><param name="ImageType" value="Folder"></OBJECT>',
             '<UL>']
    for page, title, anchors in entries:
        lines.append('<LI><OBJECT type="text/sitemap">')
        lines.append(f'<param name="Name" value="{html.escape(title)}">')
        lines.append(f'<param name="Local" value="{page}">')
        lines.append('</OBJECT>')
        if anchors:
            lines.append('<UL>')
            for a in anchors[:12]:
                lines.append('<LI><OBJECT type="text/sitemap">')
                lines.append(f'<param name="Name" value="{html.escape(a.replace("-", " ").title())}">')
                lines.append(f'<param name="Local" value="{page}#{a}">')
                lines.append('</OBJECT>')
            lines.append('</UL>')
    lines += ['</UL>', '</BODY></HTML>']
    (OUT / "RTOS-SDK.hhc").write_text("\n".join(lines), encoding="utf-8")


def write_hhk(entries: list[tuple[str, str, list[str]]]) -> None:
    lines = ['<!DOCTYPE HTML PUBLIC "-//IETF//DTD HTML//EN">',
             '<HTML><HEAD><meta name="GENERATOR" content="RTOS-SDK">',
             '</HEAD><BODY><UL>']
    for page, title, _ in entries:
        lines.append('<LI><OBJECT type="text/sitemap">')
        lines.append(f'<param name="Name" value="{html.escape(title)}">')
        lines.append(f'<param name="Local" value="{page}">')
        lines.append('</OBJECT>')
    lines += ['</UL></BODY></HTML>']
    (OUT / "RTOS-SDK.hhk").write_text("\n".join(lines), encoding="utf-8")


def write_hhp() -> None:
    files = []
    for p in sorted(OUT.glob("*.html")):
        files.append(p.name)
    files.append("style.css")
    for p in sorted((OUT / "figures").glob("*")):
        files.append(f"figures/{p.name}")
    lines = ["[OPTIONS]",
             "Compatibility=1.1",
             f"Compiled file={CHM}",
             "Contents file=RTOS-SDK.hhc",
             "Index file=RTOS-SDK.hhk",
             "Default topic=index.html",
             "Title=RTOS-SDK Technical Manual",
             "Display compile progress=No",
             "Full-text search=Yes",
             "",
             "[FILES]"]
    lines += files
    (OUT / "RTOS-SDK.hhp").write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> int:
    entries = convert()
    write_hhc(entries)
    write_hhk(entries)
    write_hhp()
    chmcmd = shutil.which("chmcmd")
    if not chmcmd:
        print("chmcmd not found; install fp-utils", flush=True)
        return 2
    subprocess.run([chmcmd, "RTOS-SDK.hhp"], cwd=OUT, check=True)
    built = OUT / CHM
    if built.exists():
        shutil.copyfile(built, CHM_PATH)
        built.unlink()
    print("wrote", CHM_PATH)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
