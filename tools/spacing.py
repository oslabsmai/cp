#!/usr/bin/env python3
"""Inserts blank lines between logical blocks inside C++ function bodies.

clang-format keeps blank lines but never adds them inside a body, so this
pass runs before it. Inside code blocks (function, control and lambda
bodies) a blank line goes:
  - after a closing brace of a statement block, unless else/catch/while,
    another closing brace or a case label follows;
  - before if/for/while/switch/try/do that follows an ordinary statement;
  - before return/throw/break/continue when the block already holds two or
    more lines before it.
Class, namespace, enum and initializer braces, continuation lines and
string, character and raw string literals are left alone.

Usage: spacing.py [--check] FILE...
"""
import re
import sys

CONTROL = ("if", "for", "while", "switch", "try", "do")
JUMPS = ("return", "throw", "break", "continue", "co_return")
CODE_WORDS = {"else", "try", "do", "const", "override", "noexcept", "mutable"}
TYPE_WORDS = {"class", "struct", "union", "enum", "namespace", "extern"}
NO_GAP_AFTER_BRACE = ("}", "else", "catch", "while", "case ", "default:", ")", ";", ",")


class Line:
    def __init__(self, text):
        self.text = text
        self.strip = text.strip()
        self.indent = len(text) - len(text.lstrip(" "))
        self.opaque = False    # starts inside a raw string or block comment
        self.code = False      # innermost brace at line start is a code block
        self.depth0 = False    # no open parenthesis in that block
        self.end = ""          # last character outside literals
        self.closes_code = False  # its first '}' closes a code block
        self.opener = -1       # index of the line that opened its block


def first_word(s):
    m = re.match(r"[A-Za-z_]\w*", s)
    return m.group(0) if m else ""


def analyze(text):
    lines = [Line(t) for t in text.split("\n")]
    stack = [("top", 0, -1)]  # (kind, outer paren depth, opener line)
    parens = 0
    words = set()   # words of the current statement at paren depth 0
    prev_tok = ""   # previous significant token
    state = "code"  # code | block | raw
    raw_end = ""
    for index, line in enumerate(lines):
        s = line.text
        line.opener = stack[-1][2]
        line.opaque = state != "code"
        line.code = stack[-1][0] == "code"
        line.depth0 = parens == 0
        first_close = True
        last = ""
        i, n = 0, len(s)
        while i < n:
            c = s[i]
            if state == "block":
                j = s.find("*/", i)
                if j < 0:
                    break
                state, i = "code", j + 2
                continue
            if state == "raw":
                j = s.find(raw_end, i)
                if j < 0:
                    break
                state, i = "code", j + len(raw_end)
                last, prev_tok = '"', '"'
                continue
            if c in " \t":
                i += 1
                continue
            if s.startswith("//", i):
                break
            if s.startswith("/*", i):
                state, i = "block", i + 2
                continue
            if c.isalpha() or c == "_":
                m = re.match(r"\w+", s[i:])
                word = m.group(0)
                k = i + len(word)
                if k < n and s[k] == '"' and word in ("R", "u8R", "uR", "UR", "LR"):
                    m2 = re.match(r'"([^(\s]*)\(', s[k:])
                    if m2:
                        raw_end = ")" + m2.group(1) + '"'
                        state, i = "raw", k + len(m2.group(0))
                        continue
                if k < n and s[k] in "\"'" and word in ("u8", "u", "U", "L"):
                    i = k
                    continue
                if parens == 0:
                    words.add(word)
                prev_tok, last, i = word, word[-1], k
                continue
            if c.isdigit():
                m = re.match(r"[0-9A-Za-z_.']+", s[i:])  # digit separators
                prev_tok, last, i = m.group(0), m.group(0)[-1], i + len(m.group(0))
                continue
            if c in "\"'":
                j = i + 1
                while j < n and s[j] != c:
                    j += 2 if s[j] == "\\" else 1
                prev_tok, last, i = c, c, j + 1
                continue
            if c == "(" or c == "[":
                parens += 1
            elif c == ")" or c == "]":
                parens -= 1
            elif c == "{":
                code = (prev_tok in (")", "]", ":", ";", "{", "}") or prev_tok in CODE_WORDS) and not (
                    words & TYPE_WORDS and prev_tok not in (")", "]"))
                stack.append(("code" if code else "data", parens, index))
                parens = 0
                words = set()
            elif c == "}":
                if first_close and i == len(s) - len(s.lstrip()):
                    line.closes_code = stack[-1][0] == "code"
                first_close = False
                if len(stack) > 1:
                    parens = stack.pop()[1]
                words = set()
            elif c == ";" and parens == 0:
                words = set()
            prev_tok, last, i = c, c, i + 1
        line.end = last
    return lines


def statement_start(lines, i):
    line = lines[i]
    if line.opaque or not line.code or not line.depth0 or not line.strip:
        return False
    if line.strip.startswith("#"):
        return False
    prev = lines[i - 1] if i > 0 else None
    return prev is not None and prev.strip != "" and prev.end in (";", "{", "}", ":")


def block_lines_before(lines, i):
    count = 0
    for k in range(i - 1, lines[i].opener, -1):
        if lines[k].strip == "":
            continue
        if lines[k].indent < lines[i].indent:  # a case label
            break
        count += 1
    return count


def space(text):
    lines = analyze(text)
    out = []
    for i, line in enumerate(lines):
        gap = False
        if i > 0 and statement_start(lines, i):
            prev = lines[i - 1]
            s = line.strip
            word = first_word(s)
            if prev.indent == line.indent and prev.strip.startswith("}") \
                    and prev.closes_code and prev.end in ("}", ";") \
                    and not s.startswith(NO_GAP_AFTER_BRACE):
                gap = True
            elif word in CONTROL and prev.end == ";":
                gap = True
            elif word in JUMPS and prev.end not in ("{", ":") \
                    and block_lines_before(lines, i) >= 2:
                gap = True
        if gap:
            out.append("")
        out.append(line.text)
    return "\n".join(out)


def main(argv):
    check = "--check" in argv
    files = [a for a in argv if a != "--check"]
    changed = []
    for path in files:
        with open(path, encoding="utf-8") as f:
            text = f.read()
        spaced = space(text)
        if spaced != text:
            changed.append(path)
            if not check:
                with open(path, "w", encoding="utf-8") as f:
                    f.write(spaced)
    if check and changed:
        print("needs blank lines between blocks:", *changed, sep="\n  ")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
