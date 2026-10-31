"""Einfaches Syntax-Highlighting (C und MATLAB) fuer die TUI.

highlight(text, lang) -> eine Liste je Zeile mit einer Klasse je Zeichen:
  "kw", "type", "str", "num", "com", "pre", "" (normal)
"""
import re

C_KW = set("if else for while do switch case default break continue return goto sizeof static const extern "
           "volatile typedef struct union enum inline".split())
C_TYPE = set("void char short int long float double signed unsigned bool size_t".split())
M_KW = set("function end if else elseif for while switch case otherwise return break continue try catch "
           "global persistent true false".split())

_C_TOKEN = re.compile(r"""
    (?P<com>//.*|/\*)
  | (?P<str>"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')
  | (?P<num>\b(?:0[xX][0-9a-fA-F]+|\d+\.?\d*(?:[eE][-+]?\d+)?)[uUlLfF]*\b)
  | (?P<id>[A-Za-z_]\w*)
""", re.X)
_M_TOKEN = re.compile(r"""
    (?P<com>%.*)
  | (?P<str>'(?:''|[^'])*')
  | (?P<num>\b\d+\.?\d*(?:[eE][-+]?\d+)?\b)
  | (?P<id>[A-Za-z_]\w*)
""", re.X)


def _ident_class(word, lang):
    if lang == "matlab":
        return "kw" if word in M_KW else ""
    if word in C_KW:
        return "kw"
    if word in C_TYPE or word.endswith("_t"):
        return "type"
    if len(word) > 1 and word.isupper():  # Makros / Konstanten
        return "num"
    return ""


def highlight(text, lang):
    """lang: "c", "matlab" oder None (keine Faerbung)."""
    lines = text.split("\n")
    if lang not in ("c", "matlab"):
        return [[""] * len(line) for line in lines]
    token = _C_TOKEN if lang == "c" else _M_TOKEN
    out, in_block = [], False
    for line in lines:
        cls = [""] * len(line)
        pos = 0
        if lang == "c" and not in_block and line.lstrip().startswith("#"):
            start = len(line) - len(line.lstrip())
            m = re.match(r"#\s*\w+", line[start:])
            end = start + (m.end() if m else 1)
            cls[start:end] = ["pre"] * (end - start)
            pos = end
            if line[pos:].lstrip().startswith("<") or line[pos:].lstrip().startswith('"'):
                rest = line[pos:]
                cls[pos:] = ["str" if c.strip() else "" for c in rest]
                pos = len(line)
        while pos < len(line):
            if in_block:
                end = line.find("*/", pos)
                stop = len(line) if end < 0 else end + 2
                cls[pos:stop] = ["com"] * (stop - pos)
                pos, in_block = stop, end < 0
                continue
            m = token.search(line, pos)
            if not m:
                break
            kind = m.lastgroup
            if kind == "id":
                c = _ident_class(m.group(), lang)
            else:
                c = kind
            cls[m.start():m.end()] = [c] * (m.end() - m.start())
            if kind == "com" and m.group() == "/*":
                end = line.find("*/", m.end())
                stop = len(line) if end < 0 else end + 2
                cls[m.start():stop] = ["com"] * (stop - m.start())
                in_block = end < 0
                pos = stop
                continue
            pos = m.end()
        out.append(cls)
    return out
