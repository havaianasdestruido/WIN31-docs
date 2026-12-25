NR==1 { dir=$0 }
NR>1  { for (i=1; i<=NF; i+=1) { print dir "\\" $i } }
