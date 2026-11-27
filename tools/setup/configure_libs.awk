# One-time setup importer (see docs/setup.md): prints the config.libs block of
# configure.py from unit_names.tsv (dtk unit, unit path, library, evidence), every
# unit NonMatching, grouped by the link map's library in link order. Units linked as
# plain objects (no .a) form the "game" library.
function helper(lib) {
  if (lib == "game") return "GameLib"
  if (lib == "homebuttonLib") return "HBMLib"
  if (lib == "bte") return "BTELib"
  if (lib == "Runtime.PPCEABI.H") return "RuntimeLib"
  if (lib ~ /^MSL_C/) return "MSLLib"
  if (lib == "TRK_Hollywood_Revolution") return "TRKLib"
  if (lib == "fmodex" || lib == "fmod_event") return "FMODLib"
  if (lib ~ /^(RwCore|RP|Rp|Rt|rt)/) return "RenderWareLib"
  if (lib == "Zlib") return "ZlibLib"
  if (lib ~ /^(libbullet|libBullet|YanAI|libMobiclip)/) return "MiddlewareLib"
  return "RVLSDKLib"
}
BEGIN { FS = "\t" }
{ if (!($3 in seen)) { seen[$3] = 1; order[++n] = $3 } units[$3] = units[$3] "            Object(NonMatching, \"" $2 "\"),\n" }
END {
  print "config.libs = ["
  for (i = 1; i <= n; i++) {
    l = order[i]
    printf "    %s(\n        \"%s\",\n        [\n%s        ],\n    ),\n", helper(l), l, units[l]
  }
  print "]"
}
