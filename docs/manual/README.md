# RTOS-SDK Technical Manual

`RTOS-SDK.chm` is the compiled English technical manual.  It covers the
architecture, build workflow, board/SoC pin maps, portable driver APIs, kernel
and POSIX interfaces, USB/filesystem/settings layers, tools, validation and
porting.

Sources:

* `src/*.md` — chapter sources.
* `figures/*.png` — generated figures.
* `gen_figures.py` — figure generator.
* `build_docs.py` — Markdown → HTML Help compiler.

Rebuild:

```sh
python3 docs/manual/gen_figures.py
python3 docs/manual/build_docs.py
```

`build_docs.py` requires `chmcmd` (Ubuntu package `fp-utils`).
The generated HTML working tree is `docs/manual/html/` and is not committed; the CHM
is committed for offline use.
