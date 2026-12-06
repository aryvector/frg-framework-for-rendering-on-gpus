# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 17's mutations: each one a change to the reference engine's Lesson 17 code (refimpl.cpp, in its
`namespace FRG::Shaders` block), a mistake a learner could make or a rule on the page is about. Test17Reflection.cpp
catches the mistakes the page calls wrong; the ones marked (passes) are changes no test here can see, and the page says
of each rule they touch that it is checked only by reading it.
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 17 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong). Under a whole-run crash, TestEngine.bat's line saying so."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: no mutation here hangs; a run builds every file again first


def pad(a, b):
    """b, with blank lines added so it has as many lines as a: the lines after it keep their numbers."""
    return b + '\n' * max(0, a.count('\n') - b.count('\n'))


# (name, [(search, replacement), ...])
M = [
    # Step 9, SplitSpirv
    ('split: a header of two words accepted',
     [('if (s.size() < 5u) return Error(', 'if (s.size() < 2u) return Error(')]),
    ('split: the magic number not checked',
     [('if (s[0] != 0x07230203u) return Error(', 'if (false) return Error(')]),
    ('split: the instructions read from word 4',
     [('size_t w = 5u;', 'size_t w = 4u;')]),
    ('split: the count taken as operands only',
     [('out.push_back(SpirvInstruction{op, s.subspan(w, count)});\n        w += count;',
       'out.push_back(SpirvInstruction{op, s.subspan(w, count)});\n        w += count + 1u;')]),
    ('split: a count of 0 taken as the end of the module',
     [('if (count == 0u) return Error(ErrorCode::InvalidSpirv, "an instruction with a word count of 0, at word " + std::to_string(w));',
       'if (count == 0u) break;')]),
    ('split: the count not checked against what is left',
     [('if (count > s.size() - w) return Error(', 'if (false) return Error(')]),
    ('split: the words kept without the first',
     [('out.push_back(SpirvInstruction{op, s.subspan(w, count)});', 'out.push_back(SpirvInstruction{op, s.subspan(w + 1u, count - 1u)});')]),
    # Step 10, ReadSpirvString
    ('string: the highest byte first',
     [('const char c = static_cast<char>((words[at] >> (8 * b)) & 0xFFu);',
       'const char c = static_cast<char>((words[at] >> (8 * (3 - b))) & 0xFFu);')]),
    ('string: ++at only when the 0 is not the first byte (fixit 17a)',
     [("if (c == '\\0') { ++at; return out; }", "if (c == '\\0') { if (b > 0) ++at; return out; }")]),
    ('string: the last word never read',
     [('for (; at < words.size(); ++at)', 'for (; at + 1u < words.size(); ++at)')]),
    # Step 11, GatherSpirvFacts
    ('facts: OpName read with 1 word',
     [('case 5: if (w.size() >= 3) { size_t at = 2; f.names', 'case 5: if (w.size() >= 1) { size_t at = 2; f.names')]),
    ('facts: the name read from word 3',
     [('case 5: if (w.size() >= 3) { size_t at = 2; f.names', 'case 5: if (w.size() >= 3) { size_t at = 3; f.names')]),
    ('facts: OpEntryPoint read with 2 words',
     [('case 15: if (w.size() >= 4) {', 'case 15: if (w.size() >= 2) {')]),
    ('facts: the entry point name read from word 2',
     [('size_t at = 3; f.entryPointName', 'size_t at = 2; f.entryPointName')]),
    ('facts: an unknown execution model taken as Vertex (passes)',
     [('case 5364: f.stage = ShaderStage::Task; break;       case 5365: f.stage = ShaderStage::Mesh; break;\n            default: break;',
       'case 5364: f.stage = ShaderStage::Task; break;       case 5365: f.stage = ShaderStage::Mesh; break;\n            default: f.stage = ShaderStage::Vertex; break;')]),
    ('facts: RayGeneration and Miss swapped (passes)',
     [('case 5313: f.stage = ShaderStage::RayGeneration; break;', 'case 5313: f.stage = ShaderStage::Miss; break;'),
      ('case 5317: f.stage = ShaderStage::Miss; break;', 'case 5317: f.stage = ShaderStage::RayGeneration; break;')]),
    ('facts: OpExecutionMode read with 3 words',
     [('case 16: if (w.size() >= 6 && w[2] == 17u)', 'case 16: if (w.size() >= 3 && w[2] == 17u)')]),
    ('facts: OpExecutionModeId read with 3 words',
     [('case 331: if (w.size() >= 6 && w[2] == 38u)', 'case 331: if (w.size() >= 3 && w[2] == 38u)')]),
    ('facts: LocalSizeId looked up when it is met',
     [('{ sizeIds = {w[3], w[4], w[5]}; sizeFromIds = true; }',
       '{ for (int k = 0; k < 3; ++k) { const auto c = f.constants.find(w[3 + k]); f.localSize[k] = c != f.constants.end() ? c->second : 1u; } }')]),
    ('facts: a missing LocalSizeId constant read as 0',
     [('f.localSize[k] = c != f.constants.end() ? c->second : 1u; }\n    return f;', 'f.localSize[k] = c != f.constants.end() ? c->second : 0u; }\n    return f;')]),
    ('facts: OpDecorate read with 2 words',
     [('case 71: if (w.size() >= 3)', 'case 71: if (w.size() >= 2)')]),
    ('facts: a decoration with no literal kept as 0 (passes)',
     [('f.decorations[w[1]][w[2]] = w.size() >= 4 ? w[3] : 1u;', 'f.decorations[w[1]][w[2]] = w.size() >= 4 ? w[3] : 0u;')]),
    ('facts: OpMemberDecorate Offset read with 4 words',
     [('if (w.size() >= 5 && w[3] == 35u)', 'if (w.size() >= 4 && w[3] == 35u)')]),
    ('facts: MatrixStride not kept (passes)',
     [('else if (w.size() >= 5 && w[3] == 7u)', 'else if (false)')]),
    ('facts: OpConstant read with 3 words',
     [('case 43: case 50: if (w.size() >= 4)', 'case 43: case 50: if (w.size() >= 3)')]),
    ('facts: OpSpecConstant not kept',
     [('case 43: case 50:', 'case 43:')]),
    ('facts: OpVariable read with 2 words',
     [('case 59: if (w.size() >= 4)', 'case 59: if (w.size() >= 2)')]),
    ('facts: OpTypeAccelerationStructureKHR not kept',
     [('|| in.opcode == 5341u) && w.size() >= 2)', ') && w.size() >= 2)')]),
    ('facts: a type read with 1 word',
     [('|| in.opcode == 5341u) && w.size() >= 2)', '|| in.opcode == 5341u) && w.size() >= 1)')]),
    # Step 12, SpirvSizeOf
    ('size: no depth limit',
     [('if (depth > 32u) return 0u;', 'if (depth > 100000000u) return 0u;')]),
    ('size: a depth limit of 2',
     [('if (depth > 32u) return 0u;', 'if (depth > 2u) return 0u;')]),
    ('size: an unknown type sized 4',
     [('const auto t = f.types.find(id); if (t == f.types.end()) return 0u;', 'const auto t = f.types.find(id); if (t == f.types.end()) return 4u;')]),
    ('size: every scalar taken as 4 bytes',
     [('case 21: case 22: return o.empty() ? 0u : o[0] / 8u;', 'case 21: case 22: return o.empty() ? 0u : 4u;')]),
    ('size: a vector counted as 4',
     [('SpirvSizeOf(f, o[0], 0u, depth + 1u) * o[1];', 'SpirvSizeOf(f, o[0], 0u, depth + 1u) * 4u;')]),
    ('size: the vector component asked at depth 0',
     [('SpirvSizeOf(f, o[0], 0u, depth + 1u) * o[1];', 'SpirvSizeOf(f, o[0]) * o[1];')]),
    ('size: the matrix column asked at depth 0',
     [('(matrixStride ? matrixStride : SpirvSizeOf(f, o[0], 0u, depth + 1u))', '(matrixStride ? matrixStride : SpirvSizeOf(f, o[0]))')]),
    ('size: the MatrixStride ignored',
     [('(matrixStride ? matrixStride : SpirvSizeOf(f, o[0], 0u, depth + 1u))', '(SpirvSizeOf(f, o[0], 0u, depth + 1u))')]),
    ('size: the array element asked at depth 0',
     [('SpirvSizeOf(f, o[0], 0u, depth + 1u)) * SpvConst(f, o[1], 0u);', 'SpirvSizeOf(f, o[0])) * SpvConst(f, o[1], 0u);')]),
    ('size: the ArrayStride ignored',
     [('(SpvHas(f, id, 6u) ? SpvDeco(f, id, 6u) :', '(false ? SpvDeco(f, id, 6u) :')]),
    ('size: a missing array length taken as 1 (passes)',
     [('SpvConst(f, o[1], 0u);', 'SpvConst(f, o[1], 1u);')]),
    ('size: the struct member asked at depth 0',
     [('end = std::max(end, offset + SpirvSizeOf(f, o[m], stride, depth + 1u));', 'end = std::max(end, offset + SpirvSizeOf(f, o[m], stride));')]),
    ('size: the last member, not the furthest end',
     [('end = std::max(end, offset + SpirvSizeOf(f, o[m], stride, depth + 1u));', 'end = offset + SpirvSizeOf(f, o[m], stride, depth + 1u);')]),
    ('size: the member\'s MatrixStride not passed down',
     [('end = std::max(end, offset + SpirvSizeOf(f, o[m], stride, depth + 1u));', 'end = std::max(end, offset + SpirvSizeOf(f, o[m], 0u, depth + 1u));')]),
    # Step 13, SpirvDescriptorType
    ('descriptor: StorageBuffer taken as a uniform buffer',
     [('if (storage == 12u) return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;', 'if (storage == 12u) return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;')]),
    ('descriptor: BufferBlock ignored',
     [('if (storage == 2u) return SpvHas(f, id, 3u) ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;',
       'if (storage == 2u) return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;')]),
    ('descriptor: other storage classes taken as uniform buffers',
     [('if (storage != 0u) return VK_DESCRIPTOR_TYPE_MAX_ENUM;', 'if (storage != 0u) return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;')]),
    ('descriptor: other storage classes read by their type (passes)',
     [('if (storage != 0u) return VK_DESCRIPTOR_TYPE_MAX_ENUM;', 'if (false) return VK_DESCRIPTOR_TYPE_MAX_ENUM;')]),
    ('descriptor: a sampled image taken as an image without its sampler',
     [('case 27: return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;', 'case 27: return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;')]),
    ('descriptor: Sampled read from the format operand',
     [('const uint32_t dim = o[1], sampled = o[5];', 'const uint32_t dim = o[1], sampled = o[6];')]),
    ('descriptor: Sampled 0 taken as storage (passes)',
     [('const uint32_t dim = o[1], sampled = o[5];', 'const uint32_t dim = o[1], sampled = o[5] != 1u ? 2u : 1u;')]),
    ('descriptor: SubpassData not told apart',
     [('if (dim == 6u) return', 'if (false) return')]),
    ('descriptor: Dim Buffer not told apart',
     [('if (dim == 5u) return', 'if (false) return')]),
    # Step 14, ReflectSpirv
    ('reflect: a refused module reflected as empty',
     [('FRG_TRY(std::vector<SpirvInstruction> instructions, SplitSpirv(s));',
       'auto split_ = SplitSpirv(s); std::vector<SpirvInstruction> instructions = split_ ? std::move(split_).Value() : std::vector<SpirvInstruction>{};')]),
    ('reflect: the stage not copied',
     [('out.stage = f.stage; ', '')]),
    ('reflect: the pointer\'s storage class taken as its type',
     [('t->second.operands.size() >= 2 ? t->second.operands[1] : 0u;', 't->second.operands.size() >= 2 ? t->second.operands[0] : 0u;')]),
    ('reflect: the push size from the last block, not the largest (passes)',
     [('out.pushConstantSize = std::max(out.pushConstantSize, SpirvSizeOf(f, type));', 'out.pushConstantSize = SpirvSizeOf(f, type);')]),
    ('reflect: the BuiltIn check only',
     [('if (SpvHas(f, v.id, 11u) || !SpvHas(f, v.id, 30u)) continue;', 'if (SpvHas(f, v.id, 11u)) continue;')]),
    ('reflect: the Location check only (passes)',
     [('if (SpvHas(f, v.id, 11u) || !SpvHas(f, v.id, 30u)) continue;', 'if (!SpvHas(f, v.id, 30u)) continue;')]),
    ('reflect: Location 0 taken as no Location',
     [('if (SpvHas(f, v.id, 11u) || !SpvHas(f, v.id, 30u)) continue;', 'if (SpvHas(f, v.id, 11u) || SpvDeco(f, v.id, 30u) == 0u) continue;')]),
    ('reflect: a scalar counted as 4 components',
     [('uint32_t components = 1u;', 'uint32_t components = 4u;')]),
    ('reflect: Uniform variables not taken as resources',
     [('if (v.storageClass != 0u && v.storageClass != 2u && v.storageClass != 12u) continue;',
       'if (v.storageClass != 0u && v.storageClass != 12u) continue;')]),
    ('reflect: a resource without DescriptorSet in set 7',
     [('b.set = SpvDeco(f, v.id, 34u);', 'b.set = SpvHas(f, v.id, 34u) ? SpvDeco(f, v.id, 34u) : 7u;')]),
    ('reflect: the names left empty (passes)',
     [('b.name = nameOf(v.id);', 'b.name = std::string();')]),
    ('reflect: an array with no length constant counted as 0',
     [('b.count = SpvConst(f, t->second.operands[1], 1u);', 'b.count = SpvConst(f, t->second.operands[1], 0u);')]),
    ('reflect: a runtime array counted as 1',
     [('b.count = 0u; inner = t->second.operands[0];', 'b.count = 1u; inner = t->second.operands[0];')]),
    ('reflect: a runtime array not unwrapped',
     [('} else if (t != f.types.end() && t->second.opcode == 29u && !t->second.operands.empty()) {', '} else if (false) {')]),
    ('reflect: the descriptor type of the array, not of its element',
     [('b.type = SpirvDescriptorType(f, v.storageClass, inner);', 'b.type = SpirvDescriptorType(f, v.storageClass, type);')]),
    ('reflect: the bindings not sorted',
     [('std::sort(out.bindings.begin()', 'if (false) std::sort(out.bindings.begin()')]),
    ('reflect: the inputs and outputs not sorted',
     [('std::sort(out.inputs.begin()', 'if (false) std::sort(out.inputs.begin()'),
      ('std::sort(out.outputs.begin()', 'if (false) std::sort(out.outputs.begin()')]),
    # Step 15, ValidateStageInterface
    ('stages: only the first input checked',
     [('for(const auto& in:c.inputs){ bool found=false;', 'for(const auto& in:c.inputs){ if(&in!=&c.inputs.front()) break; bool found=false;')]),
    ('stages: a missing output not reported',
     [('if(!found) out.push_back(', 'if(false) out.push_back(')]),
    ('stages: a wider output accepted (the maintenance4 rule)',
     [('if(o.componentCount!=in.componentCount)', 'if(o.componentCount<in.componentCount)')]),
    ('stages: an output nobody reads reported',
     [('if(!found) out.push_back("location "+std::to_string(in.location)+": an input with no output writing it"); }\n    return out; }',
       'if(!found) out.push_back("location "+std::to_string(in.location)+": an input with no output writing it"); }\n'
       '    for(const auto& o:p.outputs){ bool read=false; for(const auto& in:c.inputs) read=read||in.location==o.location;'
       ' if(!read) out.push_back("location "+std::to_string(o.location)+": an output nobody reads"); } return out; }')]),
    ('stages: the missing-output message without its location',
     [('"location "+std::to_string(in.location)+": an input with no output writing it"', '"an input with no output writing it"')]),
    ('stages: the width message without its location',
     [('out.push_back("location "+std::to_string(in.location)+": the output is "', 'out.push_back(std::string("the output is ")')]),
]
for name, pairs in M:
    for a, b in pairs: assert REF.count(a) == 1, (name, REF.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut17-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '17'], cwd=W / 'frg', stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, errors='replace', env=env)
    stopped = False
    try:
        out, _ = p.communicate(timeout=LIMIT)
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)   # the run and every process it started
        stopped = True
        out, _ = p.communicate()
    lines = out.splitlines()
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]], lines
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'no summary')
    if passing == 'no summary' and any('they crashed' in l for l in lines):   # the whole run died: TestEngine.bat says so
        return 'CAUGHT', 'the run crashed, no summary', failed, lines
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, pairs) for i, (name, pairs) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":48s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = REF
    for a, b in pairs: text = text.replace(a, pad(a, b))
    v, p, f, lines = run(text)
    print(f'{name:48s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or v == 'NO COUNT':
        for l in lines:
            if 'they crashed' in l or v == 'NO COUNT': print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
