#!/usr/bin/env bash
# One-time setup importer: regenerates config/GORMITI/symbols.txt and splits.txt
# from the Final link map and the Final ELF (symbol table and DWARF), and prints the
# config.libs block of configure.py to build/import/configure_libs.py.
# See docs/setup.md. Run from the repository root (Git Bash). To be ported to C
# with the other project tools; it is not part of the build.
set -euo pipefail

DTK=tools/bin/dtk.exe
READELF=tools/bin/binutils/powerpc-eabi-readelf.exe
ELF=orig/GORMITI/GormitiFinal.elf
MAP=orig/GORMITI/MAP/GormitiFinal.MAP
OUT=build/import
mkdir -p "$OUT"

# 1. dtk's map import fails on the map's .debug_* section layouts ("Duplicate TU in
#    .debug_info"), so drop them, and the empty first extabindex layout, first.
awk '
  /section layout$/ {
    skip = ($1 ~ /^\.debug_/)
    if ($1 == "extabindex") { xi++; skip = (xi == 1) }
  }
  /^Memory map:/ { skip = 0 }
  !skip { print }
' "$MAP" > "$OUT/GormitiFinal.nodebug.MAP"
rm -rf "$OUT/mapconfig" "$OUT/elfconfig"
"$DTK" map config "$OUT/GormitiFinal.nodebug.MAP" "$OUT/mapconfig"
"$DTK" elf config "$ELF" "$OUT/elfconfig"

# 2. symbols.txt: the map's symbols (names, sizes, alignments), with the scope the
#    ELF symbol table gives (the map has no weak binding and calls some locals global).
awk 'NR==FNR { if (match($0, /scope:[a-z]+/)) sc[$1" "$3] = substr($0, RSTART, RLENGTH); next }
     { k = $1" "$3; if ((k in sc) && match($0, /scope:[a-z]+/)) $0 = substr($0, 1, RSTART-1) sc[k] substr($0, RSTART+RLENGTH); print }' \
  "$OUT/elfconfig/symbols.txt" "$OUT/mapconfig/symbols.txt" > config/GORMITI/symbols.txt

#    The map also lists a zero-size `.text.<N>` label at the end of some objects. When it
#    shares its address with a function, dtk names the label instead of the function as the
#    target of address-pair relocations and a source-built unit fails to link; drop those.
awk 'NR==FNR { n[$3]++; next }
     !($1 ~ /^\.text\.[0-9]+$/ && n[$3] > 1)' \
  config/GORMITI/symbols.txt config/GORMITI/symbols.txt > "$OUT/symbols.filtered" \
  && cp "$OUT/symbols.filtered" config/GORMITI/symbols.txt

# 3. Compile units from DWARF: low_pc and name.
"$READELF" --debug-dump=info "$ELF" 2>/dev/null | awk '
  /DW_TAG_compile_unit/ { cu = 1; lo = ""; nm = ""; next }
  cu && /DW_AT_low_pc/ { lo = $NF; sub(/^0x/, "", lo) }
  cu && /DW_AT_name/ { nm = $0; sub(/^.*DW_AT_name *: */, "", nm); sub(/ *$/, "", nm) }
  /Abbrev Number: [0-9]+ \(DW_TAG_/ { if (cu) { print tolower(lo) "\t" nm; cu = 0 } }
' > "$OUT/cu_lowpc.tsv"

# 4. Units of the map import with their .text start.
awk '/^[^\t ].*:$/ && !/^Sections:/ { u = substr($0, 1, length($0) - 1); order[++n] = u; next }
     /^\t\.text / { s = $2; sub(/start:0x/, "", s); txt[u] = tolower(s) }
     END { for (i = 1; i <= n; i++) print order[i] "\t" txt[order[i]] }' \
  "$OUT/mapconfig/splits.txt" > "$OUT/units_text.tsv"

# 5. Pair units with compile units, then name them.
awk -f tools/setup/match_cus.awk "$OUT/cu_lowpc.tsv" "$OUT/units_text.tsv" > "$OUT/units_cu.tsv" 2> "$OUT/unused_cus.txt"
awk -f tools/setup/unit_names.awk tools/setup/shsm_units.txt "$OUT/units_cu.tsv" > "$OUT/unit_names.tsv"

# 6. splits.txt: the ELF's section table (alignments; .sdata2 as rodata, as dtk's DOL
#    analysis names it), then the map's unit ranges under their new names.
{
  sed -n '1,14p' "$OUT/elfconfig/splits.txt" | sed 's/\.sdata2     type:data/.sdata2     type:rodata/'
  echo
  awk -F'\t' 'NR==FNR { nm[$1] = $2; next }
              /^Sections:/ { hdr = 1; next }
              hdr && /^$/ { hdr = 0; next }
              hdr { next }
              /^[^\t ].*:$/ { u = substr($0, 1, length($0) - 1); if (!(u in nm)) { print "unnamed unit " u > "/dev/stderr"; exit 1 } print nm[u] ":"; next }
              { print }' "$OUT/unit_names.tsv" "$OUT/mapconfig/splits.txt"
} > config/GORMITI/splits.txt

# 7. The config.libs block.
awk -f tools/setup/configure_libs.awk "$OUT/unit_names.tsv" > "$OUT/configure_libs.py"

echo "units: $(wc -l < "$OUT/unit_names.tsv"), symbols: $(wc -l < config/GORMITI/symbols.txt)"
cut -f4 "$OUT/unit_names.tsv" | sort | uniq -c
if [ -s "$OUT/unused_cus.txt" ]; then echo "unpaired compile units:"; cat "$OUT/unused_cus.txt"; fi
