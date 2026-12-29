"""Generate one private, shared key set for a new pair of boards."""
from pathlib import Path
import secrets

path = Path(__file__).resolve().parent / "shared" / "private.h"
if path.exists():
    print("Keeping existing shared/private.h")
else:
    with path.open("x", encoding="ascii") as out:
        print("#pragma once", file=out)
        for name, size in [("AP_KEY", 8), ("WEB_KEY", 8), ("LINK_KEY", 32), ("OTA_KEY", 32)]:
            print(f'constexpr char {name}[]="{secrets.token_hex(size)}";', file=out)
    print("Keep shared/private.h private and back it up before flashing both boards.")
