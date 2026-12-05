"""Independent all-pairs certificate for the supplied and search-produced codes."""
from pathlib import Path
import sys
import json
sys.dont_write_bytecode = True
root = Path(__file__).resolve().parent
sys.path.insert(0, str(root.parent / "guided_next"))
from verify import audit
files = sorted(root.rglob("*.hex"))
print(json.dumps({str(f.relative_to(root)): audit(f) for f in files}, indent=2))
