"""What simulate.py reads from a compiled object, on Windows with MSVC (VS 2026), where Linux uses g++ -ffunction-sections,
nm, objdump -r and c++filt. Ported 3 December 2026.

    compile(cwd, src, obj, includes)   cl /c /Gy: every function in its own COMDAT section, as -ffunction-sections does
    Obj(path).defined                  decorated names defined here (nm --defined-only)
    Obj(path).undefined                decorated names used but not defined (nm -u)
    Obj(path).own                      functions this file wrote, not inline or template copies (nm's T)
    Obj(path).refs                     {function: decorated names its section refers to} (objdump -r per .text.<name>)
    Obj(path).gnu(name)                the readable name as c++filt writes it, so simulate.py's parsing serves both

A lambda's operator() and an unwinding funclet (dtor$0) are their enclosing function's, as g++ puts both in that
function's section; a dynamic initializer is no FRG function, as g++'s _GLOBAL__sub_I_ is not."""
import os, re, subprocess
from pathlib import Path

SDK = os.environ.get('VULKAN_SDK', r'C:\VulkanSDK\1.4.357.0')
SHADERC = ['/DFRG_HAS_SHADERC=1'] if Path(SDK, 'Include', 'shaderc', 'shaderc.hpp').exists() else []


def compile(cwd, src, obj, includes):
    """TestEngine.bat's compile (/std:c++20 /EHsc /bigobj, its include folders and FRG_HAS_SHADERC), with /Gy and
    without /Zi (no .pdb, nothing the symbols need)."""
    cmd = ['cl', '/nologo', '/std:c++20', '/EHsc', '/bigobj', '/W0', '/Gy', *SHADERC]
    for d in [*includes, 'third_party', 'tests', str(Path(SDK, 'Include'))]: cmd += ['/I', str(d)]
    r = subprocess.run(cmd + ['/c', str(src), '/Fo:' + str(obj)], cwd=cwd, capture_output=True, text=True)
    if r.returncode: raise SystemExit(f'cl {src}: {r.stdout[-2000:]}{r.stderr[-1000:]}')


def dumpbin(*args):
    r = subprocess.run(['dumpbin', '/nologo', *map(str, args)], capture_output=True, text=True)
    if r.returncode: raise SystemExit(f'dumpbin {args}: {r.stdout[-1000:]}')
    return r.stdout


SYM = re.compile(r'^[0-9A-F]{3,}\s+[0-9A-F]{8}\s+(SECT([0-9A-F]+)|UNDEF|ABS|DEBUG)\s+\w+\s+(\(\)\s+)?(\w+)\s+\|\s+(\S+)(?: \((.*)\))?\s*$')
SECTION = re.compile(r'^\s+Section length .*?(?:selection\s+(\d+).*)?$')


class Obj:
    def __init__(self, path):
        self.readable, self.defined, self.undefined, self.own, self.refs = {}, set(), set(), set(), {}
        func_of = {}                              # section number -> the function defined in it
        selection, last_section = {}, None
        for line in dumpbin('/symbols', path).splitlines():
            m = SYM.match(line)
            if not m:
                s = SECTION.match(line)
                if s and last_section is not None: selection[last_section] = s.group(1)
                continue
            where, sect, func, storage, name, readable = m.groups()
            last_section = None
            if readable: self.readable[name] = readable
            if name.startswith('.') or storage == 'Label': last_section = sect; continue
            if where == 'UNDEF':
                if storage == 'External': self.undefined.add(name)
                continue
            if sect is None: continue
            self.defined.add(name)
            if func:
                func_of.setdefault(sect, name)
                # nm's T: external, in .text, not a COMDAT any copy may stand for (selection 2, an inline function's or
                # a template's). /Gy gives a written function selection 1, "pick no duplicates".
                if storage == 'External' and selection.get(sect) in (None, '1'): self.own.add(name)
        section = None
        for line in dumpbin('/relocations', path).splitlines():
            m = re.match(r'^RELOCATIONS #([0-9A-F]+)\s*$', line)
            if m: section = func_of.get(m.group(1)); continue
            parts = line.split()
            if section and len(parts) >= 5 and re.fullmatch(r'[0-9A-F]{8}', parts[0]):
                self.refs.setdefault(section, set()).add(parts[4])
        for f in func_of.values(): self.refs.setdefault(f, set())

    def gnu(self, name):
        return gnu(self.readable.get(name, name))


def _closing(s, i):
    """The index of the quote closing the backtick at s[i] (MSVC writes `...' and nests them)."""
    depth = 0
    for j in range(i, len(s)):
        if s[j] == '`': depth += 1
        elif s[j] == "'":
            depth -= 1
            if depth == 0: return j
    return len(s)


def gnu(u):
    """MSVC's undecorated name as c++filt writes the g++ one: 'public: void __cdecl FRG::Core::Buffer::Write(void const
    *,unsigned __int64)const ' -> 'FRG::Core::Buffer::Write(void const*, unsigned long) const'. A function template's
    instance keeps a word before its name, as c++filt's return type ('template FRG::Core::Need<int>(int)'), which
    simulate.plain_name reads as "no definition of its own"."""
    u = u.strip().replace("`anonymous namespace'::", '(anonymous namespace)::')
    i = u.find('`')
    if i >= 0:
        if u[i + 1:].startswith(('dynamic ', 'vftable', 'string')): return '<' + u[i + 1:u.rfind("'")] + '>'   # not FRG's
        inner = u[i + 1:_closing(u, i)]
        if '(' in inner: return gnu(inner)                         # a lambda's or a funclet's enclosing function
        return '<' + inner + '>'
    u = re.sub(r'^(?:(?:public|private|protected): )?(?:static |virtual )*', '', u)
    u = re.sub(r'__cdecl |__ptr64', '', u)
    # the name's end: the parameter list, after 'operator()' or 'operator<<' when the name is an operator
    k = u.find('operator')
    if k >= 0 and re.match(r'operator\b|operator\W', u[k:]):
        paren = k + 10 if u[k + 8:k + 10] == '()' else u.index('(', k + 8)
        start = k
    else:
        depth, paren = 0, None
        for j, ch in enumerate(u):
            if ch == '<': depth += 1
            elif ch == '>': depth -= 1
            elif ch == '(' and depth == 0: paren = j; break
        if paren is None: return u
        start = paren
    depth = 0                                     # back from the name to the space before it, outside template arguments
    while start > 0:
        ch = u[start - 1]
        if ch == '>': depth += 1
        elif ch == '<': depth -= 1
        elif ch == ' ' and depth == 0: break
        start -= 1
    name, rest = u[start:paren], u[paren:]
    template = False
    if 'operator' not in name:
        segs, depth, cur = [], 0, ''
        for ch in name:
            depth += ch == '<'; depth -= ch == '>'
            cur += ch
            if depth == 0 and cur.endswith('::'): segs.append(cur[:-2]); cur = ''
        segs.append(cur)
        last = segs[-1]
        if '<' in last:
            base, owner = last.split('<')[0], (segs[-2].split('<')[0] if len(segs) > 1 else None)
            if base in (owner, '~' + str(owner)): name = '::'.join(segs[:-1] + [base])   # a class template's constructor
            else: template = True
    rest = re.sub(r'\b(class|struct|enum|union) ', '', rest)
    rest = rest.replace('(void)', '()').replace('unsigned __int64', 'unsigned long').replace('__int64', 'long')
    rest = re.sub(r'\s+', ' ', rest)
    rest = re.sub(r' ([&*])', r'\1', rest)
    rest = re.sub(r',(\S)', r', \1', rest)
    rest = re.sub(r'\)const\b', ') const', rest).strip()
    return ('template ' if template else '') + name + rest


if __name__ == '__main__':     # self-check on the names a probe file gave (3 December)
    cases = {
        'int __cdecl FRG::Core::Missing(int)': 'FRG::Core::Missing(int)',
        'public: void __cdecl FRG::Core::Buffer::Write(void const *,unsigned __int64)const ':
            'FRG::Core::Buffer::Write(void const*, unsigned long) const',
        'public: __cdecl FRG::Core::Buffer::~Buffer(void)': 'FRG::Core::Buffer::~Buffer()',
        "int __cdecl FRG::Core::`anonymous namespace'::Helper(int)": 'FRG::Core::(anonymous namespace)::Helper(int)',
        "public: __cdecl `public: void __cdecl FRG::Core::Buffer::Write(void const *,unsigned __int64)const '::`2'::<lambda_1>::operator()(int)const ":
            'FRG::Core::Buffer::Write(void const*, unsigned long) const',
        'public: __cdecl FRG::Core::Result<int>::~Result<int>(void)': 'FRG::Core::Result<int>::~Result()',
        'int __cdecl FRG::Core::Need<int>(int)': 'template FRG::Core::Need<int>(int)',
        "void __cdecl FRG::Core::`dynamic initializer for 'global''(void)": "<dynamic initializer for 'global'>",
        "int `int __cdecl FRG::Core::UseNeed(void)'::`1'::dtor$0": 'FRG::Core::UseNeed()',
        'class FRG::Core::LogMessage & __cdecl FRG::Core::operator<<(class FRG::Core::LogMessage &,enum FRG::Core::ErrorCode)':
            'FRG::Core::operator<<(LogMessage&, ErrorCode)'.replace('LogMessage&', 'FRG::Core::LogMessage&').replace('ErrorCode)', 'FRG::Core::ErrorCode)'),
        'public: bool __cdecl FRG::Core::Handle::operator()(int)const ': 'FRG::Core::Handle::operator()(int) const',
    }
    bad = [(k, gnu(k), v) for k, v in cases.items() if gnu(k) != v]
    for k, got, want in bad: print(f'{k}\n   got  {got}\n   want {want}')
    print(f'{len(cases) - len(bad)} of {len(cases)} hold')
