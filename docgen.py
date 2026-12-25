"""Repository-root entry point for ``python -m docgen``.

The implementation lives in ``tools/docgen`` as required by the project layout.
"""
from pathlib import Path
import sys

_ROOT = Path(__file__).resolve().parent
_TOOLS = _ROOT / "tools"
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from docgen.pipeline import main

if __name__ == "__main__":
    raise SystemExit(main())
