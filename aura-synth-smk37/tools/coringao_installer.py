#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Murilo's build: renames the visible "AURA Keys" of an installer page made by make_aura_installer.py to "Coringão".
#   python3 tools/coringao_installer.py IN.html OUT.html
# The copyright and licence lines stay (GPL-3.0 section 5): the footer only gains a "modified by" note.
import sys

src, dst = sys.argv[1], sys.argv[2]
page = open(src, encoding="utf-8").read()
FOOT = "AURA Keys para o SMK-37 Pro © 2026 Ledix Plugins"
if FOOT not in page:
    raise SystemExit("coringao_installer: footer not found (make_aura_installer.py changed?)")
page = page.replace(FOOT, "Coringão para o SMK-37 Pro: versão modificada por Murilo (12/2026) do firmware © 2026 Ledix Plugins")
page = page.replace("AURA-SMK37-registro.txt", "Coringao-SMK37-registro.txt")
page = page.replace("AURA Keys", "Coringão").replace("AURA KEYS", "CORINGÃO")
page = page.replace("(o AURA está instalado", "(o Coringão está instalado").replace("backup do AURA para", "backup do Coringão para")
open(dst, "w", encoding="utf-8").write(page)
print("coringao_installer:", dst, page.count("Coringão"), "names")
