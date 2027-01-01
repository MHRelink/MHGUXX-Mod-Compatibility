#!/usr/bin/env python3
"""Create a simplified-Chinese view of the verified names table."""
import argparse
import json
from pathlib import Path

try:
    from opencc import OpenCC
except ImportError as exc:
    raise SystemExit("Install/use OpenCC to make the optional simplified view") from exc


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, default=Path("local/逍遥服/decoded/物品名称表.json"))
    parser.add_argument("--output", type=Path, default=Path("local/逍遥服/decoded/物品名称表_简体.txt"))
    args = parser.parse_args()
    rows = json.loads(args.input.read_text(encoding="utf8"))
    convert = OpenCC("t2s").convert
    with args.output.open("w", encoding="utf8") as out:
        for item_id in sorted(rows, key=lambda value: int(value)):
            out.write(f"{int(item_id)}\t{convert(rows[item_id])}\n")
    print(f"Wrote {len(rows)} names to {args.output}")


if __name__ == "__main__":
    main()
