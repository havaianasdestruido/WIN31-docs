# Skip blank lines
$1 == "" {
		next;
		}

# Error check for context ids without filenames
$2 == "" && index ($0, "\t") != 1 {
		printf ("warning:  Context id %s has no filename entry.\n", $1);
		next;
		}

# Line contains both filename and context id
$2 != "" {
				fname = $2;
				contextid = $1
		}

# Line only contains filename, set contextid = nil
$2 == "" {
				fname = $1;
				contextid = "";
		}

# Process line, based on values of fname and contextid set above
{
		bang = index (fname, "!");

		if (bang == 0)
				page = "_1"
		else
		{
				page = "_" substr (fname, bang+1, 100);
				fname = substr (fname, 1, bang-1)
		}
		
		if (contextid != "")
				printf "  " fname page "\t" contextid "\n" >"map.tmp"

		printf fname "\n" >"file1.tmp"
}
 
