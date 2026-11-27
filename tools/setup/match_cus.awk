# One-time setup importer (see docs/setup.md): pairs each unit of dtk's
# map-derived splits.txt with its DWARF compile unit.
#
# Inputs (in this order):
#   1. cu_lowpc.tsv: DW_AT_low_pc (lower-case hex, no 0x; may be empty), DW_AT_name
#   2. units_text.tsv: dtk unit name, .text start (lower-case hex, no 0x; may be empty)
# Output: dtk unit name, .text start, compile-unit name (or empty), match kind
# Match kinds, tried in this order: addr (same .text start and same file stem),
# stem (the only unpaired compile unit with that stem), addronly (same .text start:
# the linker renames a second object of the same name, e.g. utils1.obj), none.
function stem(p,   s) { s=p; gsub(/[\\]/,"/",s); sub(/.*\//,"",s); sub(/\.[^.]*$/,"",s); return tolower(s) }
BEGIN{FS=OFS="\t"}
NR==FNR { ncu++; cul[ncu]=$1; cun[ncu]=$2; cus[ncu]=stem($2); next }
{ nu++; un[nu]=$1; ut[nu]=$2; ust[nu]=stem($1) }
END{
  for(i=1;i<=nu;i++) for(j=1;j<=ncu;j++) if(!used[j] && ut[i]!="" && cul[j]==ut[i] && cus[j]==ust[i]) { m[i]=j; used[j]=1; how[i]="addr"; break }
  for(i=1;i<=nu;i++) if(!(i in m)) { c=0; for(j=1;j<=ncu;j++) if(!used[j] && cus[j]==ust[i]) { c++; jj=j } if(c==1){ m[i]=jj; used[jj]=1; how[i]="stem" } }
  for(i=1;i<=nu;i++) if(!(i in m)) for(j=1;j<=ncu;j++) if(!used[j] && ut[i]!="" && cul[j]==ut[i]) { m[i]=j; used[j]=1; how[i]="addronly"; break }
  for(i=1;i<=nu;i++) print un[i], ut[i], (i in m)?cun[m[i]]:"", (i in m)?how[i]:"none"
  for(j=1;j<=ncu;j++) if(!used[j]) print "UNUSED_CU", cul[j], cun[j] > "/dev/stderr"
}
