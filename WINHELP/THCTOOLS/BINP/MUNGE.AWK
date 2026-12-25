                  { type = "TEXT"; creator = "MPS " }
/\.[pP][cC][hH]$/ { type = "DMPC"; creator = "APLC" }

        { len1 = length(pcdir) + 1;
          len2 = length($1);
          foo = macdir substr($1, len1, len2);
          bar = index(foo, "\\");
          while (bar != 0) { foo = substr(foo, 1, bar-1) ":" substr(foo, bar+1, len2);
                             bar = index(foo, "\\"); }
          if (direction == 1) print "copy -l -t \"" type "\" -c \"" creator "\" " $1 " \"" foo "\""
          else print "copy -l \"" foo "\" " $1
        }
