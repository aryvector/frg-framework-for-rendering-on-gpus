import re
TOK = re.compile(r'''
 (?P<ws>\s+)
|(?P<lc>//[^\n]*)
|(?P<bc>/\*.*?\*/)
|(?P<pp>(?<![^\n])[ \t]*\#(?:[^\n\\]|\\.)*)
|(?P<raw>R"(?P<delim>[^(\s]*)\(.*?\)(?P=delim)")
|(?P<str>(?:u8|u|U|L)?"(?:[^"\\\n]|\\.)*")
|(?P<chr>(?:u8|u|U|L)?'(?:[^'\\\n]|\\.)*')
|(?P<num>\.?\d(?:[\w.']|[eEpP][+-])*)
|(?P<id>[A-Za-z_]\w*)
|(?P<op>::|->|&&|\|\||<<=|>>=|[-+*/%&|^!=<>]=|\+\+|--|\.\.\.|.)
''', re.S | re.X)
def lex(text):
    out = []; i = 0
    while i < len(text):
        m = TOK.match(text, i)
        kind = m.lastgroup if m.lastgroup not in ('delim',) else 'raw'
        if m.group('raw') is not None: kind = 'raw'
        out.append((kind, m.group(0), i)); i = m.end()
    return out
