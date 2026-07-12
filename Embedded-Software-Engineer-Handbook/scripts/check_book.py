#!/usr/bin/env python3
"""Validate Markdown and chapter structure for the handbook."""

from __future__ import annotations

import re
import sys
from dataclasses import dataclass
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ALLOWED_STATUSES = {"Draft for Review", "Reviewed", "Locked"}
REQUIRED_FRONT_MATTER = {"title", "book", "volume", "part", "status", "language"}
CHAPTER_NAME_RE = re.compile(
    r"^Chapter(?P<number>\d{2})-[A-Za-z0-9]+(?:-[A-Za-z0-9]+)*\.md$"
)
HEADING_RE = re.compile(r"^[ \t]{0,3}(#{1,6})[ \t]+(.+?)\s*$")
FENCE_RE = re.compile(r"^[ \t]{0,3}(`{3,}|~{3,})(.*)$")
PLACEHOLDER_RE = re.compile(
    r"(?<![A-Za-z0-9_])(?:TODO|TBD)(?![A-Za-z0-9_])|待補",
    re.IGNORECASE,
)


@dataclass(frozen=True)
class ChapterInfo:
    path: Path
    title: str


def relative(path: Path) -> str:
    return path.relative_to(ROOT).as_posix()


def markdown_files() -> list[Path]:
    return sorted(
        path
        for path in ROOT.rglob("*.md")
        if ".git" not in path.parts
    )


def decode_utf8(path: Path, errors: list[str]) -> str | None:
    try:
        raw = path.read_bytes()
    except OSError as exc:
        errors.append(f"{relative(path)}: cannot read file: {exc}")
        return None

    try:
        text = raw.decode("utf-8-sig")
    except UnicodeDecodeError as exc:
        errors.append(
            f"{relative(path)}:{exc.start}: not valid UTF-8 ({exc.reason})"
        )
        return None

    if "\x00" in text:
        errors.append(f"{relative(path)}: contains a NUL byte")
    return text


def check_fences(path: Path, lines: list[str], errors: list[str]) -> None:
    opened: tuple[str, int, int] | None = None

    for line_number, line in enumerate(lines, start=1):
        match = FENCE_RE.match(line)
        if match is None:
            continue

        token = match.group(1)
        trailing = match.group(2).strip()
        if opened is None:
            opened = (token[0], len(token), line_number)
            continue

        marker, minimum_length, opening_line = opened
        if token[0] == marker and len(token) >= minimum_length and not trailing:
            opened = None

    if opened is not None:
        errors.append(
            f"{relative(path)}:{opened[2]}: unclosed {opened[0] * opened[1]} fence"
        )


def parse_front_matter(
    path: Path, lines: list[str], errors: list[str]
) -> tuple[dict[str, str], int] | None:
    if not lines or lines[0].strip() != "---":
        errors.append(f"{relative(path)}:1: chapter front matter is missing")
        return None

    closing = next(
        (index for index in range(1, len(lines)) if lines[index].strip() == "---"),
        None,
    )
    if closing is None:
        errors.append(f"{relative(path)}:1: chapter front matter is not closed")
        return None

    metadata: dict[str, str] = {}
    for index, line in enumerate(lines[1:closing], start=2):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        if ":" not in line:
            errors.append(f"{relative(path)}:{index}: malformed front matter entry")
            continue
        key, value = line.split(":", 1)
        key = key.strip()
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] and value[0] in {"'", '"'}:
            value = value[1:-1]
        if key in metadata:
            errors.append(f"{relative(path)}:{index}: duplicate front matter key '{key}'")
        metadata[key] = value

    missing = sorted(REQUIRED_FRONT_MATTER - metadata.keys())
    if missing:
        errors.append(
            f"{relative(path)}: front matter missing: {', '.join(missing)}"
        )
    return metadata, closing


def normalize_heading_title(title: str) -> str:
    """Return the visible ATX heading text without optional closing hashes."""
    return re.sub(r"[ \t]+#+[ \t]*$", "", title).strip()


def body_start(lines: list[str]) -> int:
    """Return the first body-line index, skipping front matter when present."""
    if not lines or lines[0].strip() != "---":
        return 0
    closing = next(
        (index for index in range(1, len(lines)) if lines[index].strip() == "---"),
        None,
    )
    return closing + 1 if closing is not None else 0


def headings_outside_fences(lines: list[str], start: int = 0) -> list[tuple[int, int, str]]:
    headings: list[tuple[int, int, str]] = []
    opened: tuple[str, int] | None = None

    for index, line in enumerate(lines[start:], start=start + 1):
        fence = FENCE_RE.match(line)
        if fence is not None:
            token = fence.group(1)
            trailing = fence.group(2).strip()
            if opened is None:
                opened = (token[0], len(token))
            elif token[0] == opened[0] and len(token) >= opened[1] and not trailing:
                opened = None
            continue
        if opened is not None:
            continue
        heading = HEADING_RE.match(line)
        if heading is not None:
            headings.append(
                (
                    index,
                    len(heading.group(1)),
                    normalize_heading_title(heading.group(2)),
                )
            )
    return headings


def check_document_heading(path: Path, lines: list[str], errors: list[str]) -> None:
    headings = headings_outside_fences(lines, body_start(lines))
    if not headings:
        errors.append(f"{relative(path)}: no Markdown heading")
        return

    first_line, first_level, _ = headings[0]
    if first_level != 1:
        errors.append(f"{relative(path)}:{first_line}: first heading must be H1")


def check_chapter(path: Path, text: str, errors: list[str]) -> ChapterInfo | None:
    lines = text.splitlines()
    match = CHAPTER_NAME_RE.fullmatch(path.name)
    if match is None:
        errors.append(
            f"{relative(path)}: chapter filename must use "
            "ChapterNN-English-Kebab-Case-Title.md"
        )

    parsed = parse_front_matter(path, lines, errors)
    if parsed is None:
        return None
    metadata, closing = parsed

    status = metadata.get("status")
    if status is not None and status not in ALLOWED_STATUSES:
        errors.append(
            f"{relative(path)}: invalid status '{status}'; expected one of "
            + ", ".join(sorted(ALLOWED_STATUSES))
        )
    if metadata.get("language") not in {None, "zh-TW"}:
        errors.append(f"{relative(path)}: language must be 'zh-TW'")

    headings = headings_outside_fences(lines, closing + 1)
    if not headings:
        errors.append(f"{relative(path)}: no Markdown heading after front matter")
    else:
        first_line, _, first_title = headings[0]
        title = metadata.get("title")
        if title is not None and first_title != title:
            errors.append(
                f"{relative(path)}:{first_line}: H1 does not match front matter title"
            )
        if title is not None:
            matching_titles = [item for item in headings if item[2] == title]
            if len(matching_titles) != 1:
                errors.append(
                    f"{relative(path)}: chapter title appears as a heading "
                    f"{len(matching_titles)} times"
                )

    number = match.group("number") if match is not None else None
    title = metadata.get("title", "")
    if title and number is not None and not title.startswith(f"Chapter {number} —"):
        errors.append(
            f"{relative(path)}: title chapter number does not match filename"
        )

    for line_number, line in enumerate(lines, start=1):
        if PLACEHOLDER_RE.search(line):
            errors.append(
                f"{relative(path)}:{line_number}: prohibited placeholder in chapter"
            )

    return ChapterInfo(path=path, title=title)


def main() -> int:
    errors: list[str] = []
    chapters: list[ChapterInfo] = []
    files = markdown_files()

    for path in files:
        text = decode_utf8(path, errors)
        if text is None:
            continue
        lines = text.splitlines()
        check_fences(path, lines, errors)
        check_document_heading(path, lines, errors)
        if "volumes" in path.parts and path.name.lower().startswith("chapter"):
            info = check_chapter(path, text, errors)
            if info is not None:
                chapters.append(info)

    title_to_paths: dict[str, list[Path]] = {}
    for chapter in chapters:
        title_to_paths.setdefault(chapter.title, []).append(chapter.path)
    for title, paths in title_to_paths.items():
        if title and len(paths) > 1:
            joined = ", ".join(relative(path) for path in paths)
            errors.append(f"duplicate chapter title '{title}': {joined}")

    if errors:
        print(f"FAIL check_book: {len(errors)} issue(s)")
        for error in errors:
            print(f"- {error}")
        return 1

    print(
        f"PASS check_book: {len(files)} Markdown file(s), "
        f"{len(chapters)} chapter(s)"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
