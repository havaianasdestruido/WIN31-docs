echo %1 >> \listsize.txt
for %%s in (%1\*.lst) do findsize %%s >> \listsize.txt
