"""Removes top-level function definitions from a C++ file, by qualified name (all overloads).
   python3 remove_defs.py in.cpp out.cpp Name1 Name2 ...
A name is matched as written at the definition, e.g. Buffer::Write, Buffer::~Buffer, Buffer::BufferDeleter::operator()."""
import re, sys

def body_span(s, start):
    """From the start of a definition's line, the end index (exclusive) of its body, or None for a declaration."""
    i = s.index('(', start)
    # the parameter list
    depth = 0
    while True:
        ch = s[i]
        if ch == '(': depth += 1
        elif ch == ')':
            depth -= 1
            if depth == 0: break
        i += 1
    i += 1
    # up to the body
    j = i; has_init = False; depth = 0
    while True:
        ch = s[j]
        if ch == ';' and depth == 0 and not has_init:
            # "X::~X() = default;" written out of the class is a definition too
            return j + 1 if re.search(r'=\s*default\s*$', s[i:j]) else None
        if ch == '(': depth += 1
        elif ch == ')': depth -= 1
        elif ch == ':' and depth == 0 and s[j:j+2] != '::' and s[j-1] != ':': has_init = True
        elif ch == '{' and depth == 0:
            if not has_init: break
            k = j - 1
            while s[k].isspace(): k -= 1
            if s[k] in ')}': break
            # a member initialiser's brace: skip to its match
            d = 0
            while True:
                if s[j] == '{': d += 1
                elif s[j] == '}':
                    d -= 1
                    if d == 0: break
                j += 1
        j += 1
    # the body
    d = 0
    while True:
        if s[j] == '{': d += 1
        elif s[j] == '}':
            d -= 1
            if d == 0: return j + 1
        j += 1

def remove(s, name):
    # "Name|Word" removes only the overloads of Name whose parameter list has the word Word (for overloads that belong
    # to different lessons, such as NameOf(LogLevel) and NameOf(ErrorCode)).
    # "Name|Word|N" also asks for N parameters (Allocate(layout) and Allocate(layout, variableCount) share their first
    # parameter, and belong to Lessons 30 and 42).
    name, _, word = name.partition('|')
    word, _, count = word.partition('|')
    # A class qualifier may carry template arguments at the definition: Result<void>::Result for the name Result::Result.
    parts = name.split('::')
    spelled = ''.join(re.escape(p) + r'(?:<[^<>()]*>)?::' for p in parts[:-1]) + re.escape(parts[-1])
    pat = re.compile(r'^(?![ \t/#])[^(\n]*?(?<![\w:])' + spelled + r'\s*\(', re.M)
    removed = 0; pos = 0
    while True:
        m = pat.search(s, pos)
        if not m: break
        end = body_span(s, m.start())
        if end is None: pos = m.end(); continue
        if word:
            close = s.index(')', m.end())
            if not re.search(r'\b' + re.escape(word) + r'\b', s[m.end():close]): pos = m.end(); continue
        if count:
            j, depth = m.end(), 1                          # the parameter list, to its own closing bracket
            while depth:
                depth += s[j] == '('
                depth -= s[j] == ')'
                j += 1
            inner = s[m.end():j - 1].strip()
            n, depth = (0 if not inner or inner == 'void' else 1), 0
            for ch in inner:                               # top-level commas: std::map<A, B> is one parameter
                depth += ch in '<('
                depth -= ch in '>)'
                n += ch == ',' and depth == 0
            if n != int(count): pos = m.end(); continue
        if end < len(s) and s[end] == '\n': end += 1
        s = s[:m.start()] + s[end:]; removed += 1; pos = m.start()
    return s, removed

if __name__ == '__main__':
    src = open(sys.argv[1]).read()
    for n in sys.argv[3:]:
        src, k = remove(src, n)
        if k == 0: print(f'  not found: {n}', file=sys.stderr)
    open(sys.argv[2], 'w').write(src)
