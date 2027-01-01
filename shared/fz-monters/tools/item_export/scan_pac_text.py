#!/usr/bin/env python3
"""Heuristically scan every mhfpac section for NUL-delimited CP932 text."""
import argparse
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, default=Path("local/逍遥服/plain/mhfpac.bin"))
    parser.add_argument("--json", type=Path, default=Path("local/逍遥服/decoded/mhfpac_all_strings_heuristic.json"))
    parser.add_argument("--text", type=Path, default=Path("local/逍遥服/decoded/mhfpac_all_strings_heuristic.txt"))
    args = parser.parse_args()
    data = args.input.read_bytes()
    rows = []
    for offset in range(len(data)):
        if offset and data[offset - 1] != 0:
            continue
        end = data.find(b"\0", offset)
        if end < 0 or end - offset < 2:
            continue
        try:
            text = data[offset:end].decode("cp932")
        except UnicodeDecodeError:
            continue
        if any(ord(char) < 32 and char not in "\r\n\t" for char in text):
            continue
        rows.append({"offset": offset, "text": text})
    payload = {
        "source": args.input.name,
        "encoding": "cp932",
        "method": "NUL-delimited heuristic over every byte section",
        "warning": "This includes possible binary false positives. Use mhfpac_strings.json for the verified first text pool and mhfpac_sections.json for exact lossless reconstruction.",
        "count": len(rows),
        "strings": rows,
    }
    args.json.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf8")
    with args.text.open("w", encoding="utf8") as out:
        for row in rows:
            out.write(f"{row['offset']:08x}\t{row['text']}\n")
    print(len(rows))


if __name__ == "__main__":
    main()
