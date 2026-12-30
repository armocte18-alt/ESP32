"""Copia web/index.html dentro del .ino. Ejecútalo después de cambiar la página: python web/incluir.py"""
from pathlib import Path
raiz = Path(__file__).resolve().parent.parent
ino = raiz / "EilikArcade_Unico" / "EilikArcade_Unico.ino"
ini, fin = 'R"rawliteral(', ')rawliteral"'
codigo = ino.read_text(encoding="utf-8")
pagina = (raiz / "web" / "index.html").read_text(encoding="utf-8")
assert codigo.count(ini) == codigo.count(fin) == 1 and fin not in pagina
antes, resto = codigo.split(ini)
ino.write_text(antes + ini + pagina + fin + resto.split(fin)[1], encoding="utf-8", newline="\n")
print("Página incluida en", ino.name)
