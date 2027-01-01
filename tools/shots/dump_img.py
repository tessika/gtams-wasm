#!/usr/bin/env python3
"""Extract the frame screenshot from a debug dump (the `*` key: gtams-debug-<build>-<time>.json).

The dump's `screenshot` field is a data URL (data:image/jpeg;base64,...) of a 360 px wide JPEG of
the frame (height from the view's aspect), added by web/index.html's debugDump(). This writes the
image out so it can be opened/viewed directly.

  python3 tools/shots/dump_img.py <dump.json> [out.jpg]
"""
import base64
import json
import os
import sys


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    dump = sys.argv[1]
    with open(dump) as f:
        d = json.load(f)
    s = d.get("screenshot") or ""
    if not s.startswith("data:image/") or ";base64," not in s:
        print("no screenshot in", dump)
        return 1
    head, b64 = s.split(",", 1)
    ext = "jpg" if "jpeg" in head or "jpg" in head else head.split("/")[1].split(";")[0]
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.splitext(dump)[0] + "-shot." + ext
    with open(out, "wb") as f:
        f.write(base64.b64decode(b64))
    h = d.get("hero", {})
    print(out, "(%d bytes, build %s, hero %.2f, %.2f)" % (os.path.getsize(out), d.get("build"), h.get("x", 0), h.get("z", 0)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
