# The checker's opcode and GLSL.std.450 tables, against the official grammar.
# Refuses to pass vacuously: a regex that finds nothing is a failure, not a pass.
import json, re, sys
G = sys.argv[1] if len(sys.argv) > 1 else '/usr/include/spirv/unified1'
src = open(sys.argv[2] if len(sys.argv) > 2 else 'shadertool/src/ShaderCheck.cpp').read()
core = {i['opname']: i['opcode'] for i in json.load(open(f'{G}/spirv.core.grammar.json'))['instructions']}
ext = {i['opname']: i['opcode'] for i in json.load(open(f'{G}/extinst.glsl.std.450.grammar.json'))['instructions']}
t = src[src.index('OpcodeTable()'):src.index('return table;')]
e = re.findall(r'\{"(Op\w+)",\s*(\d+)\}', t)
g = re.findall(r'\{"GLSL\.(\w+)",\s*(\d+)\}', src[src.index('GlslExtTable()'):])
bad = [x for x in e if core.get(x[0]) != int(x[1])] + [x for x in g if ext.get(x[0]) != int(x[1])]
print(f'  opcodes checked: {len(e)}, GLSL functions checked: {len(g)}, wrong: {bad or "none"}')
sys.exit(1 if bad or len(e) < 50 or len(g) < 30 else 0)
