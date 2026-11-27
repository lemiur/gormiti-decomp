# One-time setup importer (see docs/setup.md): names every unit of dtk's
# map-derived splits.txt after its real translation unit.
#
# Inputs (in this order):
#   1. a list of SHSM unit paths (revolution/, Runtime.PPCEABI.H/, MSL_C/, MetroTRK/), one per line
#   2. units_cu.tsv: dtk unit name, .text start, DWARF compile-unit name (or empty), match kind
# Output: dtk unit name, new unit name, library, evidence
#
# Evidence, in order of preference:
#   dwarf    the compile unit's DW_AT_name, relative to Z:\Gormiti\Code\Main\
#   map      the object path the link map records (MSL, MetroTRK)
#   shsm     the path the SHSM project uses for the same object of the same library
#   rule     <library dir>/<object stem>.<ext>: extension and directory unconfirmed
function bs2fs(p) { gsub(/[\\]/, "/", p); return p }
function base(p) { p = bs2fs(p); sub(/.*\//, "", p); return p }
function stem(p) { p = base(p); sub(/\.[^.]*$/, "", p); return p }
BEGIN { FS = OFS = "\t"
  sdk["ai"]=1; sdk["arc"]=1; sdk["ax"]=1; sdk["axfx"]=1; sdk["base"]=1; sdk["bte"]=1; sdk["dsp"]=1
  sdk["dvd"]=1; sdk["esp"]=1; sdk["euart"]=1; sdk["exi"]=1; sdk["fs"]=1; sdk["gx"]=1; sdk["ipc"]=1
  sdk["kpad"]=1; sdk["mem"]=1; sdk["mix"]=1; sdk["mtx"]=1; sdk["nand"]=1; sdk["os"]=1; sdk["pad"]=1
  sdk["sc"]=1; sdk["si"]=1; sdk["sp"]=1; sdk["tpl"]=1; sdk["usb"]=1; sdk["vi"]=1; sdk["wenc"]=1; sdk["wpad"]=1
  sdkdir["homebuttonLib"]="hbm"; sdkdir["NdevExi2A"]="NdevExi2AD"
}
NR == FNR { shsm[++ns] = $0; next }
{
  u = $1; cu = $3; lib = ""; obj = u
  if (index(u, ".a/")) { lib = substr(u, 1, index(u, ".a/") - 1); obj = substr(u, index(u, ".a/") + 3) }
  libout = (lib == "") ? "game" : lib
  if (cu != "") {
    p = bs2fs(cu); sub(/^Z:\/Gormiti\/Code\/Main\//, "", p)
    gsub(/ /, "_", p)  # dtk split lines cannot hold spaces ("FMA Borders")
    print u, p, libout, "dwarf"; next
  }
  o = bs2fs(obj)
  if (lib ~ /^MSL_C/) {
    p = o; sub(/^.*\/PowerPC_EABI_Support\/MSL\//, "", p); sub(/\.o$/, (lib ~ /C\+\+/) ? ".cpp" : ".c", p)
    print u, p, libout, "map"; next
  }
  if (lib == "TRK_Hollywood_Revolution") {
    p = o; sub(/^.*\/metrotrk\/metrotrk\//, "", p); sub(/\.o$/, (p ~ /__exception/) ? ".s" : ".c", p)
    print u, "MetroTRK/" p, libout, "map"; next
  }
  s = stem(o); sub(/\.cpp$/, "", s)
  prefix = ""
  if (lib == "Runtime.PPCEABI.H") prefix = "Runtime.PPCEABI.H/"
  else if (lib in sdkdir) prefix = "revolution/" sdkdir[lib] "/"
  else if (lib in sdk) prefix = "revolution/" lib "/"
  if (prefix != "") {
    hit = ""
    for (i = 1; i <= ns; i++) if (index(shsm[i], prefix) == 1 && stem(shsm[i]) == s) { hit = shsm[i]; break }
    if (hit != "") { print u, hit, libout, "shsm"; next }
    ext = (lib == "homebuttonLib") ? ".cpp" : ".c"
    print u, prefix s ext, libout, "rule"; next
  }
  if (obj ~ /\.cpp\.obj$/) { print u, lib "/" s ".cpp", libout, "rule"; next }
  print u, ((lib == "") ? "game" : lib) "/" s ".c", libout, "rule"
}
