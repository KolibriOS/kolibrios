#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 KolibriOS team
"""Table-driven tests for check_patch.py.

The description and reflow tests need markdown-it-py==4.3.0.
"""

import importlib.util
import os
import re
import subprocess
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
CHECK = os.path.normpath(os.path.join(HERE, os.pardir, "check_patch.py"))
ROOT = os.path.normpath(os.path.join(HERE, os.pardir, os.pardir))
CONTRIBUTING = os.path.join(ROOT, "CONTRIBUTING.md")
QUOTE_RE = re.compile(r'"([^"]*)"')
HEADING_RE = re.compile(r"^(#{1,6})\s+(.+?)\s*$")
QUOTE_HEAD_RE = re.compile(r"^CONTRIBUTING\.md § ([^:]+): ")
ENV: dict[str, str] = {
    key: value
    for key, value in os.environ.items()
    if not key.startswith("GIT_")
    and not key.startswith("PR_")
    and key
    not in (
        "GITEA_STEP_SUMMARY",
        "GITHUB_STEP_SUMMARY",
        "GITHUB_SERVER_URL",
        "GITHUB_REPOSITORY",
    )
}
ENV.update(
    {
        "GIT_CONFIG_NOSYSTEM": "1",
        "GIT_CONFIG_GLOBAL": os.devnull,
        "GIT_CONFIG_SYSTEM": os.devnull,
    }
)

CASES: list[tuple[str, int, str]] = [
    ("x: clean", 0, "no findings"),
    (
        "x: no blank\nbody",
        1,
        "the body is not separated from the header by one empty line",
    ),
    (
        "x: two blanks\n\n\nbody",
        1,
        "the body is not separated from the header by one empty line",
    ),
    (
        "x: long header " + "x" * 60,
        1,
        "the header is 75 characters, the limit is 72",
    ),
    (
        "x: long body\n\n" + " ".join(["word"] * 15),
        1,
        "body line 3 is 74 characters, the limit is 72",
    ),
    ("x: long token\n\n" + "a" * 80, 0, "no findings"),
    (
        "x: long url\n\nSee https://example.com/" + "a" * 80,
        0,
        "no findings",
    ),
    (
        "x: wrong case\n\nCo-Authored-By: A <a@b.c>",
        0,
        "a trailer must start with `Co-authored-by:`: "
        + "Co-Authored-By: A <a@b.c>",
    ),
    (
        "x: bad trailer\n\nCo-authored-by: A",
        1,
        "Co-authored-by must be `NAME <EMAIL>`: Co-authored-by: A",
    ),
    (
        "x: empty assisted\n\nAssisted-by:",
        1,
        "Assisted-by must name the agent: Assisted-by:",
    ),
    (
        "x: blank assisted\n\nAssisted-by:   ",
        1,
        "Assisted-by must name the agent: Assisted-by:" + "   ",
    ),
    (
        "x: spaced trailer\n\n Co-authored-by: A <a@b.c>",
        0,
        "a trailer must start with `Co-authored-by:`: "
        + " Co-authored-by: A <a@b.c>",
    ),
    ("x: " + "y" * 69, 0, "no findings"),
    (
        "x: good\n\nCo-authored-by: A <a@b.c>\nAssisted-by: DeepSeek V4",
        0,
        "no findings",
    ),
]

DESCRIPTION_CASES: list[tuple[str, str, int, str]] = [
    ("x: clean", "Assisted-by: DeepSeek V4", 0, "no findings"),
    (
        "x: " + "y" * 80,
        "",
        1,
        "the header is 83 characters, the limit is 72",
    ),
    (
        "x: bad",
        "Co-authored-by: A",
        1,
        "Co-authored-by must be `NAME <EMAIL>`: Co-authored-by: A",
    ),
    (
        "x: warn",
        "Co-Authored-By: A <a@b.c>",
        0,
        "a trailer must start with `Co-authored-by:`: "
        + "Co-Authored-By: A <a@b.c>",
    ),
    ("x: leading blank", "\nAssisted-by: DeepSeek V4", 0, "no findings"),
]


def git(repo: str, *args: str) -> None:
    subprocess.run(
        ["git", "-C", repo, *args],
        check=True,
        capture_output=True,
        text=True,
        env=ENV,
    )


def out(repo: str, *args: str) -> str:
    result = subprocess.run(
        ["git", "-C", repo, *args],
        check=True,
        capture_output=True,
        text=True,
        env=ENV,
    )
    return result.stdout.strip()


def init_repo(repo: str) -> str:
    """A repository with a root commit and its revision."""
    git(repo, "init", "-q")
    git(repo, "config", "user.email", "a@b.c")
    git(repo, "config", "user.name", "A")
    git(
        repo,
        "commit",
        "-q",
        "--allow-empty",
        "--cleanup=verbatim",
        "-m",
        "root",
    )
    return out(repo, "rev-parse", "HEAD")


def add_commit(repo: str, message: str, *extra: str) -> None:
    git(
        repo,
        "commit",
        "-q",
        "--allow-empty",
        "--cleanup=verbatim",
        *extra,
        "-m",
        message,
    )


def run_check(
    repo: str, *revs: str, env: dict[str, str] | None = None
) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, CHECK, *revs],
        cwd=repo,
        env=ENV if env is None else env,
        check=False,
        capture_output=True,
        text=True,
    )


def run_message(message: str) -> subprocess.CompletedProcess[str]:
    with tempfile.TemporaryDirectory() as repo:
        base = init_repo(repo)
        add_commit(repo, message)
        return run_check(repo, base, "HEAD")


def run_description(
    title: str,
    body: str,
    summary: str | None = None,
    summary_var: str = "GITEA_STEP_SUMMARY",
    number: str | None = None,
) -> subprocess.CompletedProcess[str]:
    env = {**ENV, "PR_TITLE": title, "PR_BODY": body}
    if summary is not None:
        env[summary_var] = summary
    if number is not None:
        env["PR_NUMBER"] = number
    return subprocess.run(
        [sys.executable, CHECK, "--description"],
        env=env,
        check=False,
        capture_output=True,
        text=True,
    )


def section_text(text: str) -> dict[str, str]:
    lines = text.splitlines()
    headings: list[tuple[int, int, str]] = []
    for number, line in enumerate(lines):
        match = HEADING_RE.match(line)
        if match is not None:
            headings.append((number, len(match.group(1)), match.group(2)))
    sections: dict[str, str] = {}
    for position, (number, level, title) in enumerate(headings):
        end = len(lines)
        for later, later_level, _ in headings[position + 1 :]:
            if later_level <= level:
                end = later
                break
        sections[title] = "\n".join(lines[number + 1 : end])
    return sections


def quote_blocks(path: str) -> list[tuple[str, list[str]]]:
    with open(path, encoding="utf-8") as source:
        lines = source.read().splitlines()
    blocks: list[tuple[str, list[str]]] = []
    index = 0
    while index < len(lines):
        text = lines[index].strip()
        if not text.startswith("# CONTRIBUTING.md § "):
            index += 1
            continue
        block: list[str] = []
        while index < len(lines):
            text = lines[index].strip()
            if not text.startswith("#"):
                break
            block.append(text.lstrip("#").strip())
            index += 1
        joined = " ".join(block)
        match = QUOTE_HEAD_RE.match(joined)
        if match is None:
            continue
        fragments = [m.group(1) for m in QUOTE_RE.finditer(joined)]
        blocks.append((match.group(1), fragments))
    return blocks


class CheckPatchTest(unittest.TestCase):
    def test_cases(self) -> None:
        for message, want_rc, want_text in CASES:
            with self.subTest(message=message):
                result = run_message(message)
                self.assertEqual(
                    want_rc,
                    result.returncode,
                    result.stdout + result.stderr,
                )
                self.assertIn(want_text, result.stdout)

    def test_merge_commit(self) -> None:
        with tempfile.TemporaryDirectory() as repo:
            base = init_repo(repo)
            branch = out(repo, "symbolic-ref", "--short", "HEAD")
            git(repo, "checkout", "-q", "-b", "feature")
            add_commit(repo, "x: feature")
            git(repo, "checkout", "-q", branch)
            add_commit(repo, "x: mainline")
            git(
                repo,
                "merge",
                "-q",
                "--no-ff",
                "feature",
                "-m",
                "Merge branch 'feature'",
            )
            result = run_check(repo, base, "HEAD")
            self.assertEqual(1, result.returncode, result.stdout)
            self.assertIn(
                "merge commits are prohibited; "
                + "rebase the branch on the target",
                result.stdout,
            )

    def test_unresolvable_ref(self) -> None:
        with tempfile.TemporaryDirectory() as repo:
            git(repo, "init", "-q")
            result = run_check(repo, "nope", "HEAD")
            self.assertEqual(2, result.returncode)
            self.assertEqual(
                "check-patch: cannot resolve nope\n", result.stderr
            )

    def test_head_unresolvable(self) -> None:
        with tempfile.TemporaryDirectory() as repo:
            init_repo(repo)
            result = run_check(repo, "HEAD", "nope")
        self.assertEqual(2, result.returncode)
        self.assertEqual("check-patch: cannot resolve nope\n", result.stderr)

    def test_empty_refs(self) -> None:
        result = subprocess.run(
            [sys.executable, CHECK, "", ""],
            env=ENV,
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(2, result.returncode)
        self.assertIn(
            "the base and head revisions are required", result.stderr
        )

    def test_usage(self) -> None:
        result = subprocess.run(
            [sys.executable, CHECK],
            env=ENV,
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(2, result.returncode)
        self.assertIn("usage: ", result.stderr)

    def test_empty_header(self) -> None:
        with tempfile.TemporaryDirectory() as repo:
            base = init_repo(repo)
            add_commit(repo, "", "--allow-empty-message")
            result = run_check(repo, base, "HEAD")
        self.assertEqual(1, result.returncode, result.stdout)
        self.assertIn("the commit has no header", result.stdout)

    def test_commits_are_checked_in_order(self) -> None:
        with tempfile.TemporaryDirectory() as repo:
            base = init_repo(repo)
            add_commit(repo, "x: one\n\nCo-authored-by: A")
            add_commit(repo, "x: two\n\nCo-authored-by: A")
            result = run_check(repo, base, "HEAD")
        self.assertEqual(1, result.returncode, result.stdout)
        self.assertLess(
            result.stdout.find("x: one"), result.stdout.find("x: two")
        )

    def test_warning_prefix(self) -> None:
        result = run_message("x: warn\n\nCo-Authored-By: A <a@b.c>")
        self.assertIn("- warning: ", result.stdout)

    def test_warning_counts(self) -> None:
        result = run_message("x: warn\n\nCo-Authored-By: A <a@b.c>")
        self.assertEqual(0, result.returncode, result.stdout)
        self.assertIn(
            "check-patch: 0 error(s), 1 warning(s) in 1 commit(s)",
            result.stdout,
        )

    def test_commit_step_summary(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "summary.md")
            with tempfile.TemporaryDirectory() as repo:
                base = init_repo(repo)
                add_commit(repo, "x: bad\n\nCo-authored-by: A")
                result = run_check(
                    repo,
                    base,
                    "HEAD",
                    env={**ENV, "GITEA_STEP_SUMMARY": path},
                )
            with open(path, encoding="utf-8") as source:
                summary = source.read()
        self.assertEqual(1, result.returncode, result.stdout)
        self.assertIn(
            "check-patch: 1 error(s), 0 warning(s) in 1 commit(s)",
            result.stdout,
        )
        self.assertIn("### check-patch: 1 error(s), 0 warning(s)", summary)
        self.assertIn("#### commit ", summary)
        self.assertIn("Co-authored-by must be `NAME <EMAIL>`", summary)

    def test_section_link_trailing_slash(self) -> None:
        with tempfile.TemporaryDirectory() as repo:
            git(repo, "init", "-q")
            git(repo, "config", "user.email", "a@b.c")
            git(repo, "config", "user.name", "A")
            git(repo, "commit", "-q", "--allow-empty", "-m", "root")
            base = out(repo, "rev-parse", "HEAD")
            git(
                repo,
                "commit",
                "-q",
                "--allow-empty",
                "-m",
                "x: bad\n\nCo-authored-by: A",
            )
            env = {
                **ENV,
                "GITHUB_SERVER_URL": "https://example.com/",
                "GITHUB_REPOSITORY": "o/r",
            }
            result = subprocess.run(
                [sys.executable, CHECK, base, "HEAD"],
                cwd=repo,
                env=env,
                check=False,
                capture_output=True,
                text=True,
            )
            self.assertEqual(1, result.returncode, result.stdout)
            self.assertIn(
                "[CONTRIBUTING.md § Multiple authors]"
                + "(https://example.com/o/r/src/branch/main/"
                + "CONTRIBUTING.md#multiple-authors)",
                result.stdout,
            )


class QuoteFormatTest(unittest.TestCase):
    def test_quotes_exist_in_their_sections(self) -> None:
        with open(CONTRIBUTING, encoding="utf-8") as source:
            text = source.read()
        sections = section_text(text)
        blocks = quote_blocks(CHECK)
        self.assertTrue(blocks)
        for section, fragments in blocks:
            self.assertIn(section, sections)
            self.assertTrue(fragments, section)
            for fragment in fragments:
                self.assertIn(fragment, sections[section], section)


class DescriptionTest(unittest.TestCase):
    def test_description(self) -> None:
        for title, body, want_rc, want_text in DESCRIPTION_CASES:
            with self.subTest(title=title):
                result = run_description(title, body)
                self.assertEqual(
                    want_rc,
                    result.returncode,
                    result.stdout + result.stderr,
                )
                self.assertIn(want_text, result.stdout)

    def fixed(self, title: str, body: str) -> tuple[str, str]:
        result = run_description(title, body)
        self.assertEqual(1, result.returncode, result.stdout)
        marker = "check-patch: fixed description:\n\n"
        self.assertIn(marker, result.stdout)
        fixed = result.stdout.split(marker, 1)[1].strip()
        for line in fixed.splitlines():
            self.assertLessEqual(len(line), 72, fixed)
        fixed_title, fixed_body = fixed.split("\n\n", 1)
        again = run_description(fixed_title, fixed_body)
        self.assertEqual(0, again.returncode, again.stdout)
        return fixed_title, fixed_body

    def test_fixed_description(self) -> None:
        title = "x: a long description"
        body = " ".join(["word"] * 30)
        fixed_title, fixed_body = self.fixed(title, body)
        self.assertEqual(title, fixed_title)
        self.assertEqual(
            [
                " ".join(["word"] * 14),
                " ".join(["word"] * 14),
                " ".join(["word"] * 2),
            ],
            fixed_body.splitlines(),
        )

    def test_fixed_description_in_step_summary(self) -> None:
        for name in ("GITEA_STEP_SUMMARY", "GITHUB_STEP_SUMMARY"):
            with (
                self.subTest(name=name),
                tempfile.TemporaryDirectory() as directory,
            ):
                path = os.path.join(directory, "summary.md")
                result = run_description(
                    "x: long", " ".join(["word"] * 30), path, name
                )
                self.assertEqual(1, result.returncode, result.stdout)
                with open(path, encoding="utf-8") as source:
                    summary = source.read()
                marker = "check-patch: fixed description:\n\n"
                fixed = result.stdout.split(marker, 1)[1].strip()
                block = "### check-patch: fixed description\n\n"
                block += "```text\n" + fixed + "\n```\n"
                self.assertIn(block, summary)

    def test_section_link(self) -> None:
        env = {
            **ENV,
            "PR_TITLE": "x: long header " + "x" * 60,
            "PR_BODY": "",
            "GITHUB_SERVER_URL": "https://example.com",
            "GITHUB_REPOSITORY": "o/r",
        }
        result = subprocess.run(
            [sys.executable, CHECK, "--description"],
            env=env,
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(1, result.returncode, result.stdout)
        self.assertIn(
            "[CONTRIBUTING.md § Length]"
            + "(https://example.com/o/r/src/branch/main/"
            + "CONTRIBUTING.md#length)",
            result.stdout,
        )

    def test_squash_suffix(self) -> None:
        for length, want_rc in ((65, 0), (66, 1), (69, 1)):
            with self.subTest(length=length):
                title = "x: " + "y" * (length - 3)
                result = run_description(title, "", number="790")
                self.assertEqual(want_rc, result.returncode, result.stdout)
        result = run_description("x: " + "y" * 66, "", number="790")
        self.assertIn(
            "the header with ` (#790)` is 76 characters, the limit is 72",
            result.stdout,
        )
        plain = run_description("x: " + "y" * 66, "")
        self.assertEqual(0, plain.returncode, plain.stdout)
        long_title = "x: " + "z" * 72
        result = run_description(long_title, "", number="790")
        self.assertIn(
            "the header is 75 characters, the limit is 72",
            result.stdout,
        )
        self.assertNotIn("with ` (#790)`", result.stdout)

    def test_squash_suffix_is_not_in_the_fixed_description(self) -> None:
        title = "x: " + "y" * 66
        body = " ".join(["word"] * 20)
        result = run_description(title, body, number="790")
        self.assertEqual(1, result.returncode, result.stdout)
        marker = "check-patch: fixed description:\n\n"
        self.assertIn(marker, result.stdout)
        fixed = result.stdout.split(marker, 1)[1].strip()
        self.assertEqual(title, fixed.split("\n\n", 1)[0])
        self.assertNotIn("(#790)", fixed)

    def test_non_length_error_needs_no_parser(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            with open(
                os.path.join(directory, "markdown_it.py"),
                "w",
                encoding="utf-8",
            ) as blocker:
                blocker.write("raise ImportError('no parser')\n")
            env = {
                **ENV,
                "PR_TITLE": "x: bad",
                "PR_BODY": "Co-authored-by: A",
                "PYTHONPATH": directory,
            }
            result = subprocess.run(
                [sys.executable, CHECK, "--description"],
                env=env,
                check=False,
                capture_output=True,
                text=True,
            )
        self.assertEqual(1, result.returncode, result.stdout)
        self.assertIn("NAME <EMAIL>", result.stdout)
        self.assertNotIn("Traceback", result.stderr)

    def test_fence_is_lengthened_in_summary(self) -> None:
        body = " ".join(["word"] * 20) + "\n\n```\ncode\n```\n"
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "summary.md")
            result = run_description("x: fence", body, path)
            self.assertEqual(1, result.returncode, result.stdout)
            with open(path, encoding="utf-8") as source:
                summary = source.read()
        self.assertIn("````text\n", summary)
        self.assertIn("\n````\n", summary)

    def test_no_fixed_description_for_a_fenced_line(self) -> None:
        body = "```\n" + " ".join(["word"] * 20) + "\n```"
        result = run_description("x: fence", body)
        self.assertEqual(1, result.returncode, result.stdout)
        self.assertIn(
            "body line 4 is 99 characters, the limit is 72",
            result.stdout,
        )
        self.assertNotIn("fixed description", result.stdout)

    def test_trailer_is_split_from_prose(self) -> None:
        body = " ".join(["word"] * 20) + "\nAssisted-by: DeepSeek V4"
        _, fixed_body = self.fixed("x: trailer", body)
        self.assertEqual(
            [
                " ".join(["word"] * 14),
                " ".join(["word"] * 6),
                "Assisted-by: DeepSeek V4",
            ],
            fixed_body.splitlines(),
        )

    def test_paragraph_is_refilled(self) -> None:
        body = (
            "Check a pull request's commit series and description "
            "against the rules in\n"
            "CONTRIBUTING.md: message pattern, line length, author "
            "trailers and merge\ncommits."
        )
        _, fixed_body = self.fixed("x: short", body)
        self.assertEqual(
            [
                "Check a pull request's commit series and description "
                + "against the rules",
                "in CONTRIBUTING.md: message pattern, line length, author "
                + "trailers and",
                "merge commits.",
            ],
            fixed_body.splitlines(),
        )

    def test_code_table_and_heading_are_kept(self) -> None:
        body = (
            "This prose line is long enough that it has to be re-filled "
            "by the checker.\n"
            "\n"
            "# A heading\n"
            "\n"
            "```\n"
            "code stays\n"
            "```\n"
            "\n"
            "| a | b |\n"
            "| --- | --- |\n"
        )
        _, fixed_body = self.fixed("x: blocks", body)
        self.assertEqual(
            [
                "This prose line is long enough that it has to be re-filled "
                + "by the",
                "checker.",
                "",
                "# A heading",
                "",
                "```",
                "code stays",
                "```",
                "",
                "| a | b |",
                "| --- | --- |",
            ],
            fixed_body.splitlines(),
        )

    def test_html_block_is_kept(self) -> None:
        body = (
            "This prose line is long enough that it has to be re-filled "
            "by the checker.\n"
            "\n"
            "<details>\n"
            "<summary>keep</summary>\n"
            "  indented line\n"
            "</details>\n"
        )
        _, fixed_body = self.fixed("x: html", body)
        self.assertEqual(
            [
                "This prose line is long enough that it has to be re-filled "
                + "by the",
                "checker.",
                "",
                "<details>",
                "<summary>keep</summary>",
                "  indented line",
                "</details>",
            ],
            fixed_body.splitlines(),
        )

    def test_unordered_list_is_refilled(self) -> None:
        from markdown_it import MarkdownIt

        body = "- " + " ".join(["word"] * 20)
        _, fixed_body = self.fixed("x: list", body)
        self.assertEqual(
            [
                "- " + " ".join(["word"] * 14),
                "  " + " ".join(["word"] * 6),
            ],
            fixed_body.splitlines(),
        )
        tokens = MarkdownIt("default").parse(fixed_body)
        self.assertEqual("bullet_list_open", tokens[0].type)

    def test_ordered_list_is_refilled(self) -> None:
        from markdown_it import MarkdownIt

        for marker, first in (("1. ", 14), ("10. ", 13), ("100. ", 13)):
            with self.subTest(marker=marker):
                body = marker + " ".join(["word"] * 20)
                _, fixed_body = self.fixed("x: list", body)
                self.assertEqual(
                    [
                        marker + " ".join(["word"] * first),
                        " " * len(marker)
                        + " ".join(["word"] * (20 - first)),
                    ],
                    fixed_body.splitlines(),
                )
                tokens = MarkdownIt("default").parse(fixed_body)
                self.assertEqual("ordered_list_open", tokens[0].type)

    def test_quote_is_refilled(self) -> None:
        body = "> " + " ".join(["word"] * 20)
        _, fixed_body = self.fixed("x: quote", body)
        self.assertEqual(
            [
                "> " + " ".join(["word"] * 14),
                "> " + " ".join(["word"] * 6),
            ],
            fixed_body.splitlines(),
        )

    def test_nested_quote_is_refilled(self) -> None:
        for marker in ("> > ", ">  > ", ">   > > "):
            with self.subTest(marker=marker):
                trailer = marker + "Assisted-by: DeepSeek V4"
                body = marker + " ".join(["word"] * 20) + "\n" + trailer
                _, fixed_body = self.fixed("x: quote", body)
                fixed_lines = fixed_body.splitlines()
                self.assertEqual(trailer, fixed_lines[-1])
                for line in fixed_lines[:-1]:
                    self.assertTrue(line.startswith(marker), fixed_body)

    def test_hard_break_is_kept(self) -> None:
        for marker in ("  ", "\\"):
            with self.subTest(marker=marker):
                body = "first" + marker + "\n" + " ".join(["word"] * 20)
                _, fixed_body = self.fixed("x: break", body)
                self.assertEqual(
                    [
                        "first" + marker,
                        " ".join(["word"] * 14),
                        " ".join(["word"] * 6),
                    ],
                    fixed_body.splitlines(),
                )

    def test_hard_break_in_a_list_item(self) -> None:
        body = "- first  \n" + " ".join(["word"] * 20)
        _, fixed_body = self.fixed("x: list", body)
        self.assertEqual(
            [
                "- first  ",
                "  " + " ".join(["word"] * 14),
                "  " + " ".join(["word"] * 6),
            ],
            fixed_body.splitlines(),
        )

    def test_no_fixed_description_without_a_long_line(self) -> None:
        body = "short lines\nthat would be re-filled\n\nCo-authored-by: A"
        result = run_description("x: bad", body)
        self.assertEqual(1, result.returncode, result.stdout)
        self.assertIn(
            "Co-authored-by must be `NAME <EMAIL>`: Co-authored-by: A",
            result.stdout,
        )
        self.assertNotIn("fixed description", result.stdout)


class ReflowTest(unittest.TestCase):
    def test_reflow_is_idempotent(self) -> None:
        spec = importlib.util.spec_from_file_location("check_patch", CHECK)
        assert spec is not None and spec.loader is not None
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        message = "\n\n".join(
            [
                "x: t",
                (
                    "A paragraph that is long enough to be wrapped by the "
                    "reflow when it runs."
                ),
                "- " + " ".join(["word"] * 20),
                "> " + " ".join(["word"] * 20),
                "```\ncode stays\n```",
                "Assisted-by: DeepSeek V4",
            ]
        )
        fixed = module.reflow(message)
        self.assertEqual(fixed, module.reflow(fixed))


if __name__ == "__main__":
    unittest.main()
