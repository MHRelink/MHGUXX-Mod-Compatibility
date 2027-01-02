#!/usr/bin/env python3
"""Validate manual.txt and export the standalone Accel Axe control tables.

The in-game book and the two files in the package root share this one source
of truth.  The Markdown file is easy to read and diff; the CSV file uses
UTF-8 with BOM so it opens directly in spreadsheet applications.
"""
from __future__ import annotations

import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANUAL = ROOT / "runtime_mods" / "accel-axe-official" / "manual.txt"
MARKDOWN = ROOT / "爆速斧武器操作指南.md"
CSV_OUT = ROOT / "爆速斧武器操作指南.csv"

PAGES_EXPECTED = 6
MAX_ROWS = 9

READABLE_MACROS = (
    ("{ANALOG_U}", "左摇杆上"),
    ("{ANALOG_D}", "左摇杆下"),
    ("{ANALOG_L}", "左摇杆左"),
    ("{ANALOG_R}", "左摇杆右"),
    ("{ANALOG}", "左摇杆"),
    ("{ZL}", "ZL"),
    ("{ZR}", "ZR"),
    ("{X}", "X"),
    ("{A}", "A"),
    ("{B}", "B"),
    ("{R}", "R"),
    ("{Y}", "Y"),
)


def table_text(text: str) -> str:
    """Turn control tokens into a readable table cell."""
    for macro, label in READABLE_MACROS:
        text = text.replace(macro, label)
    if re.search(r"\{[^}]+\}", text):
        raise ValueError("manual.txt contains an unknown macro")
    text = re.sub(r"\s*([+/→])\s*", r" \1 ", text)
    text = re.sub(r"([\u3400-\u9fff])([A-Za-z0-9])", r"\1 \2", text)
    text = re.sub(r"([A-Za-z0-9])([\u3400-\u9fff])", r"\1 \2", text)
    return re.sub(r"\s+", " ", text).strip()


def parse_manual(path: Path = MANUAL):
    text = path.read_text(encoding="utf-8")
    text = text.lstrip("\ufeff").replace("\r\n", "\n").replace("\r", "\n").strip()
    blocks = text.split("\n\n")
    if len(blocks) != PAGES_EXPECTED:
        raise ValueError(f"expected {PAGES_EXPECTED} manual pages, found {len(blocks)}")
    pages = []
    for number, block in enumerate(blocks, 1):
        lines = block.split("\n")
        heading = lines[0]
        if not heading or "\t" in heading:
            raise ValueError(f"page {number}: invalid heading")
        if any(bad in heading for bad in ("≥", "；")):
            raise ValueError(f"page {number}: unsupported heading glyph")
        rows = []
        for line_no, line in enumerate(lines[1:], 2):
            if line.count("\t") != 1:
                raise ValueError(
                    f"page {number} line {line_no}: expected exactly one TAB"
                )
            input_text, action_text = line.split("\t")
            if not input_text or not action_text:
                raise ValueError(f"page {number} line {line_no}: empty table cell")
            for cell in (input_text, action_text):
                if any(bad in cell for bad in ("≥", "；")):
                    raise ValueError(
                        f"page {number} line {line_no}: unsupported glyph in cell"
                    )
            rows.append((table_text(input_text), table_text(action_text)))
        if not rows:
            raise ValueError(f"page {number}: empty table")
        if len(rows) > MAX_ROWS:
            raise ValueError(f"page {number}: {len(rows)} rows exceeds {MAX_ROWS}")
        pages.append((heading, rows))
    return pages


def markdown(pages) -> str:
    lines = [
        "# 爆速斧武器操作指南",
        "",
        "来源：官方 Runtime Mods 模组的游戏内「猎人笔记 → 武器操作指南」，"
        "按本体武器的分页表格规范填写。",
        "",
        "输入符号：`+` 表示同时输入，`/` 表示可选分支，`→` 表示连续输入；"
        "「左摇杆」对应游戏内的摇杆图标。",
        "",
    ]
    for heading, rows in pages:
        lines.extend([
            f"## {heading}",
            "",
            "| 输入 | 动作 |",
            "| --- | --- |",
        ])
        for input_text, action_text in rows:
            escaped_input = input_text.replace("|", "\\|")
            escaped_action = action_text.replace("|", "\\|")
            lines.append(f"| {escaped_input} | {escaped_action} |")
        lines.append("")
    return "\n".join(lines).rstrip() + "\n"


def write_outputs(pages) -> None:
    MARKDOWN.write_text(markdown(pages), encoding="utf-8", newline="\n")
    with CSV_OUT.open("w", encoding="utf-8-sig", newline="") as handle:
        writer = csv.writer(handle, lineterminator="\r\n")
        writer.writerow(["页码", "标题", "输入", "动作"])
        for number, (heading, rows) in enumerate(pages, 1):
            for input_text, action_text in rows:
                writer.writerow([number, heading, input_text, action_text])


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    try:
        pages = parse_manual()
    except (OSError, UnicodeError, ValueError) as error:
        print(f"export_manual: {error}", file=sys.stderr)
        return 1
    write_outputs(pages)
    row_count = sum(len(rows) for _, rows in pages)
    print(f"manual: {len(pages)} pages, {row_count} rows")
    print(f"markdown: {MARKDOWN.name}")
    print(f"csv: {CSV_OUT.name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
