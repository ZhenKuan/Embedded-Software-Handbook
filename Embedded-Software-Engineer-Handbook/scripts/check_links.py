#!/usr/bin/env python3
"""Check that local Markdown links stay in the repository and exist."""

from __future__ import annotations

import os
import re
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit


ROOT = Path(__file__).resolve().parents[1]
REFERENCE_LINK_RE = re.compile(
    r"^[ \t]{0,3}\[[^\]\n]+\]:[ \t]*(<[^>\n]+>|\S+)"
)
FENCE_RE = re.compile(r"^[ \t]{0,3}(`{3,}|~{3,})(.*)$")
WINDOWS_ABSOLUTE_RE = re.compile(r"^[A-Za-z]:[\\/]")
SCHEME_RE = re.compile(r"^[A-Za-z][A-Za-z0-9+.-]*:")


def relative(path: Path) -> str:
    return path.relative_to(ROOT).as_posix()


def markdown_files() -> list[Path]:
    return sorted(
        path
        for path in ROOT.rglob("*.md")
        if ".git" not in path.parts
    )


def without_fenced_code(text: str) -> list[tuple[int, str]]:
    result: list[tuple[int, str]] = []
    opened: tuple[str, int] | None = None
    for line_number, line in enumerate(text.splitlines(), start=1):
        fence = FENCE_RE.match(line)
        if fence is not None:
            token = fence.group(1)
            trailing = fence.group(2).strip()
            if opened is None:
                opened = (token[0], len(token))
            elif token[0] == opened[0] and len(token) >= opened[1] and not trailing:
                opened = None
            continue
        if opened is None:
            result.append((line_number, line))
    return result


def mask_inline_code(line: str) -> str:
    """Mask complete CommonMark-style code spans while preserving offsets."""
    masked = list(line)
    index = 0

    while index < len(line):
        if line[index] == "\\":
            index += 2
            continue
        if line[index] != "`":
            index += 1
            continue

        opening = index
        while index < len(line) and line[index] == "`":
            index += 1
        delimiter_length = index - opening

        search = index
        closing: tuple[int, int] | None = None
        while search < len(line):
            candidate = line.find("`", search)
            if candidate == -1:
                break
            end = candidate
            while end < len(line) and line[end] == "`":
                end += 1
            if end - candidate == delimiter_length:
                closing = (candidate, end)
                break
            search = end

        if closing is None:
            continue

        for position in range(opening, closing[1]):
            masked[position] = " "
        index = closing[1]

    return "".join(masked)


def matching_square_bracket(line: str, opening: int) -> int | None:
    depth = 1
    index = opening + 1
    while index < len(line):
        character = line[index]
        if character == "\\":
            index += 2
            continue
        if character == "[":
            depth += 1
        elif character == "]":
            depth -= 1
            if depth == 0:
                return index
        index += 1
    return None


def matching_parenthesis(line: str, opening: int) -> int | None:
    """Find a link's closing parenthesis, honoring nesting and escapes."""
    depth = 1
    index = opening + 1
    angle_destination = False
    content_seen = False
    quoted_title: str | None = None

    while index < len(line):
        character = line[index]
        if character == "\\":
            index += 2
            continue

        if quoted_title is not None:
            if character == quoted_title:
                quoted_title = None
            index += 1
            continue

        if angle_destination:
            if character == ">":
                angle_destination = False
            index += 1
            continue

        if not content_seen:
            if character.isspace():
                index += 1
                continue
            content_seen = True
            if character == "<":
                angle_destination = True
                index += 1
                continue

        if (
            depth == 1
            and character in {"'", '"'}
            and index > opening + 1
            and line[index - 1].isspace()
        ):
            quoted_title = character
            index += 1
            continue

        if character == "(":
            depth += 1
        elif character == ")":
            depth -= 1
            if depth == 0:
                return index
        index += 1
    return None


def inline_link_destinations(line: str) -> list[str]:
    """Extract inline link/image destinations without using a lossy regex."""
    destinations: list[str] = []
    index = 0

    while index < len(line):
        if line[index] == "\\":
            index += 2
            continue
        if line[index] != "[":
            index += 1
            continue

        closing_bracket = matching_square_bracket(line, index)
        if closing_bracket is None:
            index += 1
            continue
        opening_parenthesis = closing_bracket + 1
        if (
            opening_parenthesis >= len(line)
            or line[opening_parenthesis] != "("
        ):
            index = closing_bracket + 1
            continue

        closing_parenthesis = matching_parenthesis(line, opening_parenthesis)
        if closing_parenthesis is None:
            index = opening_parenthesis + 1
            continue

        destinations.append(line[opening_parenthesis + 1 : closing_parenthesis])
        index = closing_parenthesis + 1

    return destinations


def destination_path(raw_destination: str) -> str:
    destination = raw_destination.strip()
    if destination.startswith("<"):
        closing = destination.find(">")
        if closing != -1:
            return destination[1:closing]
    return destination.split(maxsplit=1)[0]


def has_exact_case(requested: Path) -> bool:
    """Detect link spelling that only succeeds on a case-insensitive filesystem."""
    if os.name != "nt":
        return True

    try:
        parts = requested.relative_to(ROOT).parts
    except ValueError:
        return False

    current = ROOT
    for part in parts:
        try:
            names = {entry.name for entry in current.iterdir()}
        except OSError:
            return False
        if part not in names:
            return False
        current /= part
    return True


def check_destination(
    source: Path,
    line_number: int,
    raw_destination: str,
    errors: list[str],
) -> None:
    destination = destination_path(raw_destination)
    if not destination or destination.startswith("#"):
        return

    if destination.startswith("//"):
        return

    if WINDOWS_ABSOLUTE_RE.match(destination) or destination.startswith(("/", "\\")):
        errors.append(
            f"{relative(source)}:{line_number}: absolute local link is not allowed: "
            f"{destination}"
        )
        return

    if SCHEME_RE.match(destination):
        scheme = urlsplit(destination).scheme.lower()
        if scheme == "file":
            errors.append(
                f"{relative(source)}:{line_number}: file URI is not allowed: {destination}"
            )
        return

    path_part = unquote(destination.split("#", 1)[0].split("?", 1)[0])
    if not path_part:
        return

    requested = Path(os.path.abspath(source.parent / Path(path_part)))
    candidate = requested.resolve()
    try:
        candidate.relative_to(ROOT)
    except ValueError:
        errors.append(
            f"{relative(source)}:{line_number}: link escapes repository: {destination}"
        )
        return

    if not candidate.exists():
        errors.append(
            f"{relative(source)}:{line_number}: missing link target: {destination}"
        )
    elif not has_exact_case(requested):
        errors.append(
            f"{relative(source)}:{line_number}: link target case does not match "
            f"filesystem: {destination}"
        )


def main() -> int:
    errors: list[str] = []
    checked_links = 0
    files = markdown_files()

    for source in files:
        try:
            text = source.read_text(encoding="utf-8-sig")
        except (OSError, UnicodeDecodeError) as exc:
            errors.append(f"{relative(source)}: cannot read UTF-8 Markdown: {exc}")
            continue

        for line_number, line in without_fenced_code(text):
            visible_line = mask_inline_code(line)
            destinations = inline_link_destinations(visible_line)
            reference = REFERENCE_LINK_RE.match(visible_line)
            if reference is not None:
                destinations.append(reference.group(1))
            for destination in destinations:
                checked_links += 1
                check_destination(source, line_number, destination, errors)

    if errors:
        print(f"FAIL check_links: {len(errors)} issue(s), {checked_links} link(s) checked")
        for error in errors:
            print(f"- {error}")
        return 1

    print(
        f"PASS check_links: {checked_links} link(s) across "
        f"{len(files)} Markdown file(s)"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
