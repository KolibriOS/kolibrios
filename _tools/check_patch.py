#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 KolibriOS team
"""Check a pull request's commits against CONTRIBUTING.md.

Usage:
    check_patch.py <base> <head>
    check_patch.py --description

--description reads PR_TITLE and PR_BODY and checks them as one commit
message, which is the message a squash merge builds; PR_NUMBER, when set,
adds the ` (#N)` suffix the merge appends to the header. A body line over
the limit also prints the description with its paragraphs re-filled.

A warning is reported but does not change the exit status; an error does.
"""

import os
import re
import subprocess
import sys
import textwrap
from itertools import groupby

HEADER_LIMIT = 72
BODY_LIMIT = 72

SECTIONS = {
    "pattern": ("Message pattern", "message-pattern"),
    "length": ("Length", "length"),
    "authors": ("Multiple authors", "multiple-authors"),
    "merge": ("Merge commits", "merge-commits"),
}

COAUTHOR_VALUE_RE = re.compile(r"^ (.+) <([^<> ]+@[^<> ]+)>$")
ASSISTED_VALUE_RE = re.compile(r"^ (.+)$")
URL_RE = re.compile(r"\b[a-z][\w.+-]*://\S+", re.IGNORECASE)
TRAILER_KEY_RE = re.compile(
    r"^\s*(co-authored-by|assisted-by)\s*:(.*)$", re.IGNORECASE
)
TRAILER_KEYS = {
    "co-authored-by": "Co-authored-by",
    "assisted-by": "Assisted-by",
}


def git(*args: str) -> str:
    return subprocess.run(
        ["git", *args],
        check=True,
        capture_output=True,
        encoding="utf-8",
        errors="replace",
    ).stdout


def section_link(key: str) -> str:
    title, anchor = SECTIONS[key]
    server = os.environ.get("GITHUB_SERVER_URL")
    repository = os.environ.get("GITHUB_REPOSITORY")
    if server and repository:
        server = server.rstrip("/")
        url = f"{server}/{repository}/src/branch/main/CONTRIBUTING.md"
        return f"[CONTRIBUTING.md § {title}]({url}#{anchor})"
    return f"CONTRIBUTING.md § {title} (#{anchor})"


def width_applies(line: str) -> bool:
    """The width applies unless the line is one token, a URL or a trailer."""
    return (
        len(line.split()) > 1
        and URL_RE.search(line) is None
        and TRAILER_KEY_RE.match(line) is None
    )


def long_lines(lines: list[str]) -> list[tuple[int, str]]:
    """The body lines over the limit, each with its message line number."""
    return [
        (number, line)
        for number, line in enumerate(lines[1:], start=2)
        if len(line) > BODY_LIMIT and width_applies(line)
    ]


QUOTE_RE = re.compile(r"^(\s*(?:>\s?)+)")
LIST_RE = re.compile(r"^(?:[-*+]|\d{1,9}[.)])\s+")


def split_quote(line: str) -> tuple[str, str]:
    """The blockquote prefix of the line and the text after it."""
    prefix = ""
    while match := QUOTE_RE.match(line):
        prefix += match.group(1)
        line = line[match.end() :]
    return prefix, line


def split_hard_breaks(lines: list[str]) -> list[tuple[str, str]]:
    """The paragraph as text segments and the marker of each hard break."""
    segments: list[tuple[str, str]] = []
    words: list[str] = []
    for line in lines:
        text = line.rstrip()
        if text.endswith("\\"):
            marker = "\\"
            text = text[:-1].rstrip()
        elif line.endswith("  "):
            marker = "  "
        else:
            marker = ""
        words.append(text.strip())
        if marker:
            segments.append((" ".join(filter(None, words)), marker))
            words = []
    segments.append((" ".join(filter(None, words)), ""))
    return [segment for segment in segments if any(segment)]


def wrap_paragraph(
    lines: list[str], indent: str, continuation: str
) -> list[str]:
    """The paragraph re-filled as a whole, its hard breaks kept."""
    wrapped: list[str] = []
    for position, (text, marker) in enumerate(split_hard_breaks(lines)):
        part = textwrap.wrap(
            text,
            width=BODY_LIMIT - len(marker),
            initial_indent=indent if position == 0 else continuation,
            subsequent_indent=continuation,
            break_long_words=False,
            break_on_hyphens=False,
        )
        if part and marker:
            part[-1] += marker
        wrapped.extend(part)
    return wrapped


def line_prefix(line: str) -> tuple[str, str]:
    """The container prefix of the first line and its blank continuation."""
    quote, rest = split_quote(line)
    spaces = rest[: len(rest) - len(rest.lstrip())]
    prefix = quote + spaces
    rest = rest[len(spaces) :]
    match = LIST_RE.match(rest)
    if match is None:
        return prefix, prefix
    marker = match.group(0)
    return prefix + marker, prefix + " " * len(marker)


def strip_line(line: str, first: bool) -> str:
    """The line without its blockquote prefix and, if first, its marker."""
    _, rest = split_quote(line)
    rest = rest.lstrip()
    if first and (match := LIST_RE.match(rest)):
        rest = rest[match.end() :]
    return rest


def reflow_segment(raw: list[str]) -> list[str]:
    """One paragraph re-filled under its container prefix."""
    prefix, continuation = line_prefix(raw[0])
    stripped = [
        strip_line(line, number == 0) for number, line in enumerate(raw)
    ]
    return wrap_paragraph(stripped, prefix, continuation)


def reflow_paragraph(raw: list[str]) -> list[str]:
    """One parser paragraph re-filled, its trailer lines left as they are."""
    reflowed: list[str] = []
    for trailer, lines in groupby(
        raw,
        key=lambda line: bool(
            TRAILER_KEY_RE.match(strip_line(line, False))
        ),
    ):
        chunk = list(lines)
        reflowed.extend(chunk if trailer else reflow_segment(chunk))
    return reflowed


def reflow(message: str) -> str:
    """The message with its prose paragraphs re-filled to the limit."""
    lines = message.splitlines()
    if not lines:
        return message
    body = lines[1:]
    # The parser is needed only for the printed description.
    from markdown_it import MarkdownIt

    tokens = MarkdownIt("default", {"html": True}).parse("\n".join(body))
    ranges = [
        token.map
        for token in tokens
        if token.type == "paragraph_open" and token.map is not None
    ]
    reflowed = [lines[0]]
    index = 0
    for start, end in ranges:
        reflowed += body[index:start] + reflow_paragraph(body[start:end])
        index = end
    return "\n".join(reflowed + body[index:])


def check_message(
    message: str, header_extra: str = ""
) -> list[tuple[str, str, str]]:
    """The findings of one commit message as (severity, section, text).

    The header extra is counted in the header length only; it is the
    suffix a squash merge appends to the pull request title.
    """
    found: list[tuple[str, str, str]] = []
    lines = message.splitlines()
    while lines and lines[-1] == "":
        lines.pop()
    subject = lines[0] if lines else ""

    # CONTRIBUTING.md § Message pattern: "The commit message should look like
    # this:"; "Commit message header"; "Commit message body, if needed";
    # "Commit message body should be separated from the header by one empty
    # line".
    if subject == "":
        found.append(("error", "pattern", "the commit has no header"))
    if len(lines) > 1 and (
        lines[1] != "" or (len(lines) > 2 and lines[2] == "")
    ):
        found.append(
            (
                "error",
                "pattern",
                "the body is not separated from the header by one empty line",
            )
        )

    # CONTRIBUTING.md § Length: "Maximum number of characters in a commit
    # header is **72** (standard for **Git**). Also, **72** is the maximum
    # length of a line in a commit body."
    header = subject + header_extra
    if len(header) > HEADER_LIMIT:
        if header_extra and len(subject) <= HEADER_LIMIT:
            text = (
                f"the header with `{header_extra}` is {len(header)} "
                f"characters, the limit is {HEADER_LIMIT}"
            )
        else:
            text = (
                f"the header is {len(subject)} "
                f"characters, the limit is {HEADER_LIMIT}"
            )
        found.append(("error", "length", text))
    for number, line in long_lines(lines):
        found.append(
            (
                "error",
                "length",
                (
                    f"body line {number} is "
                    f"{len(line)} characters, the limit is "
                    f"{BODY_LIMIT}"
                ),
            )
        )

    # CONTRIBUTING.md § Multiple authors: "Co-authored-by: ANOTHER-NAME
    # <ANOTHER-NAME@EXAMPLE.COM>"; "Assisted-by: AGENT_NAME".
    for line in lines:
        trailer = TRAILER_KEY_RE.match(line)
        if trailer is None:
            continue
        name = TRAILER_KEYS[trailer.group(1).lower()]
        value = trailer.group(2)
        if not line.startswith(name + ":"):
            found.append(
                (
                    "warning",
                    "authors",
                    f"a trailer must start with `{name}:`: " + line,
                )
            )
        if name == "Co-authored-by":
            if not COAUTHOR_VALUE_RE.match(value):
                found.append(
                    (
                        "error",
                        "authors",
                        "Co-authored-by must be `NAME <EMAIL>`: " + line,
                    )
                )
        elif value.strip() == "" or not ASSISTED_VALUE_RE.match(value):
            found.append(
                (
                    "error",
                    "authors",
                    "Assisted-by must name the agent: " + line,
                )
            )
    return found


def check_commit(sha: str) -> list[tuple[str, str, str]]:
    return check_message(git("show", "-s", "--format=%B", sha))


def append_summary(text: str) -> None:
    """Append the text to the step summary, when the runner provides one."""
    path = os.environ.get("GITEA_STEP_SUMMARY") or os.environ.get(
        "GITHUB_STEP_SUMMARY"
    )
    if path:
        with open(path, "a", encoding="utf-8") as summary:
            summary.write(text)


def report(
    groups: list[tuple[str, str, list[tuple[str, str, str]]]], noun: str
) -> int:
    """Print the findings, write the step summary and return the exit code."""
    if not groups:
        print("check-patch: no findings")
        return 0
    errors = 0
    warnings = 0
    for _, _, found in groups:
        for severity, _, _ in found:
            if severity == "error":
                errors += 1
            else:
                warnings += 1
    counts = f"{errors} error(s), {warnings} warning(s)"
    print(f"check-patch: {counts} in {len(groups)} {noun}")
    lines: list[str] = []
    for label, subject, found in groups:
        print(f"\n{label} ({subject})")
        lines.append(f"#### {label} ({subject})")
        lines.append("")
        for severity, key, text in found:
            prefix = "warning: " if severity == "warning" else ""
            line = f"- {prefix}{section_link(key)}: {text}"
            print(f"  {line}")
            lines.append(line)
        lines.append("")
    append_summary(
        f"### check-patch: {errors} error(s), {warnings} warning(s)\n\n"
        + "\n".join(lines)
        + "\n"
    )
    return 1 if errors else 0


def check_description() -> int:
    """Check the pull request title and body as one commit message."""
    title = os.environ.get("PR_TITLE", "")
    body = os.environ.get("PR_BODY", "")
    number = os.environ.get("PR_NUMBER", "")
    extra = f" (#{number})" if number else ""
    lines = body.splitlines()
    while lines and lines[0].strip() == "":
        lines.pop(0)
    message = title + "\n\n" + "\n".join(lines)
    found = check_message(message, extra)
    groups = [("PR description", title, found)] if found else []
    code = report(groups, "description(s)")
    if code:
        if long_lines(message.splitlines()):
            fixed = reflow(message)
            if fixed != message:
                print("\ncheck-patch: fixed description:\n")
                print(fixed)
                fence = "```"
                while fence in fixed:
                    fence += "`"
                append_summary(
                    "### check-patch: fixed description\n\n"
                    + f"{fence}text\n{fixed}\n{fence}\n"
                )
    return code


def main() -> int:
    if len(sys.argv) == 2 and sys.argv[1] == "--description":
        return check_description()
    if len(sys.argv) != 3:
        print(f"usage: {sys.argv[0]} <base> <head>", file=sys.stderr)
        print(f"       {sys.argv[0]} --description", file=sys.stderr)
        return 2
    base, head = sys.argv[1], sys.argv[2]
    if not base or not head:
        print(
            "check-patch: the base and head revisions are required",
            file=sys.stderr,
        )
        return 2
    for ref in (base, head):
        try:
            git("rev-parse", "--verify", f"{ref}^{{commit}}")
        except subprocess.CalledProcessError:
            print(f"check-patch: cannot resolve {ref}", file=sys.stderr)
            return 2
    try:
        commits = git("rev-list", "--reverse", f"{base}..{head}").split()
        merges = set(git("rev-list", "--merges", f"{base}..{head}").split())
    except subprocess.CalledProcessError:
        print(f"check-patch: cannot list {base}..{head}", file=sys.stderr)
        return 2

    groups: list[tuple[str, str, list[tuple[str, str, str]]]] = []
    for sha in commits:
        subject = git("show", "-s", "--format=%s", sha).strip()
        found: list[tuple[str, str, str]] = []
        # CONTRIBUTING.md § Merge commits: "Merge commits are **prohibited**
        # in the project"; "Use **rebase** to keep your branch up to date."
        if sha in merges:
            found.append(
                (
                    "error",
                    "merge",
                    (
                        "merge commits are prohibited; "
                        "rebase the branch on the target"
                    ),
                )
            )
        found.extend(check_commit(sha))
        if found:
            groups.append((f"commit {sha[:12]}", subject, found))

    return report(groups, "commit(s)")


if __name__ == "__main__":
    sys.exit(main())
