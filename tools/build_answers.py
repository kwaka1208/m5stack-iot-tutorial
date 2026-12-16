#!/usr/bin/env python3
"""iot.cpp / iot.js の、テンプレート版と各節の完成版を作る（メンテナンス用）

元原稿は tools/iot.src.cpp と tools/iot.src.js。
「//@ block 名前」から「//@ end」までが1つの部品で、
「//@ at 節」のあとに、その節で書き上がる中身を書く（start はテンプレートの空欄）。
各節の版では、その節までで最も新しい中身を使う。

  python3 tools/build_answers.py          # src/iot.cpp・dashboard/iot.js・answers/ を作り直す
  python3 tools/build_answers.py --check  # 作り直す必要がないかを確かめる（CI用）
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# 節の順番（slug と、answers/ のフォルダー名に付ける節番号）
CHAPTERS = [
    ("start", None),
    ("display-buttons", "2-1"),
    ("sensor", "2-2"),
    ("non-blocking", "2-3"),
    ("wifi", "3-1"),
    ("web-api", "3-2"),
    ("mqtt-publish", "3-3"),
    ("dashboard", "4-1"),
    ("remote-control", "4-2"),
    ("alert", "5-1"),
    ("battery", "5-2"),
    ("security", "5-3"),
]
ORDER = {slug: i for i, (slug, _) in enumerate(CHAPTERS)}


def parse(path):
    """元原稿を、共通の行と部品の並びに分ける"""
    items = []  # ("text", line) または ("block", 名前, 共通の頭, {節: 行の一覧})
    block = None
    current = None
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(keepends=True), 1):
        stripped = line.strip()
        if stripped.startswith("//@ block "):
            if block:
                sys.exit(f"{path}:{number}: block の中で block が始まっています")
            block = [stripped.split(None, 2)[2], [], {}]
            current = None
        elif stripped.startswith("//@ at "):
            if not block:
                sys.exit(f"{path}:{number}: block の外に at があります")
            chapter = stripped.split(None, 2)[2]
            if chapter not in ORDER:
                sys.exit(f"{path}:{number}: 知らない節です: {chapter}")
            current = block[2].setdefault(chapter, [])
        elif stripped == "//@ end":
            if not block or "start" not in block[2]:
                sys.exit(f"{path}:{number}: block に「//@ at start」がありません")
            items.append(("block", *block))
            block = None
        elif stripped.startswith("//@"):
            sys.exit(f"{path}:{number}: 知らない指示です: {stripped}")
        elif block is None:
            items.append(("text", line))
        elif current is None:
            block[1].append(line)
        else:
            current.append(line)
    if block:
        sys.exit(f"{path}: block が「//@ end」で閉じられていません")
    return items


def render(items, chapter):
    limit = ORDER[chapter]
    out = []
    for item in items:
        if item[0] == "text":
            out.append(item[1])
            continue
        _, _, head, versions = item
        best = max((c for c in versions if ORDER[c] <= limit), key=ORDER.get)
        body = versions[best]
        if body:
            out.extend(head)
            out.extend(body)
    return "".join(out)


def main():
    check = "--check" in sys.argv
    sources = {
        "iot.cpp": (parse(ROOT / "tools/iot.src.cpp"), ROOT / "src/iot.cpp"),
        "iot.js": (parse(ROOT / "tools/iot.src.js"), ROOT / "dashboard/iot.js"),
    }
    outputs = {}
    for name, (items, template_path) in sources.items():
        outputs[template_path] = render(items, "start")
        for slug, number in CHAPTERS[1:]:
            outputs[ROOT / f"answers/{number}-{slug}/{name}"] = render(items, slug)

    stale = []
    for path, text in outputs.items():
        if not path.exists() or path.read_text(encoding="utf-8") != text:
            stale.append(path.relative_to(ROOT))
            if not check:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text, encoding="utf-8")
    if check and stale:
        print("作り直しが必要です（python3 tools/build_answers.py を実行してください）:")
        for path in stale:
            print(f"  {path}")
        sys.exit(1)
    if not check:
        print(f"{len(stale)} 個のファイルを書き出しました")


if __name__ == "__main__":
    main()
