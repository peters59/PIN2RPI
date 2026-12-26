O="${1:?Zielordner angeben}"; K="${KICAD_CLI:-kicad-cli}"
venv/Scripts/python tools/sch.py "$O" && "$K" sch export netlist -o out/n.net "$O/PIN2RPI.kicad_sch" && venv/Scripts/python tools/check.py out/n.net && "$K" sch export pdf -o "$O/PIN2RPI-Schaltplan.pdf" "$O/PIN2RPI.kicad_sch"; "$K" sch erc --severity-all -o out/erc.rpt "$O/PIN2RPI.kicad_sch"; grep -oE '^\[[a-z_]+\]' out/erc.rpt | sort | uniq -c; grep -A3 '^\[' out/erc.rpt | head -12
rm -f out/s-*; pdftoppm -r 110 -png "$O/PIN2RPI-Schaltplan.pdf" out/s
