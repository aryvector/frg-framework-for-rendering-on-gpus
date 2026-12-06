# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 49's mutations: each one change to the reference framework's Lesson 49 code (refimpl.cpp), a mistake against
one of the page's rules, named with its step. Test49Formats.cpp must catch every one, except those marked (passes): the
ones the page says no test can see ("checked only by reading it").
    python3 mutations.py COURSE > mutations.out
The tests, TestMain and TestCraft are compiled once; refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then links. ONLY='name|name' runs only those (and "unchanged").
DRYRUN=1 checks every search string and stops before any compile. Each search string must occur exactly once."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref  # noqa: E402

C = Path(sys.argv[1]); H = Path(os.environ.get('FRG_REF', 'MAINTAINERS/engine_reference'))   # FRG_REF: a patched copy
REF = (H / 'refimpl.cpp').read_text()
M = [
    # Step 9: normalized numbers
    ('9 unorm read: not over 2^b - 1', 'return float(double(value) / double((uint64_t(1) << bits) - 1u));', 'return float(double(value) / double(uint64_t(1) << bits));'),
    ('9 unorm write: truncated', 'return uint32_t(std::floor(f * double((uint64_t(1) << bits) - 1u) + 0.5));', 'return uint32_t(f * double((uint64_t(1) << bits) - 1u));'),
    ('9 unorm write: no clamp', 'const double f = std::clamp(double(value), 0.0, 1.0);\n    return uint32_t', 'const double f = double(value);\n    return uint32_t'),
    ('9 unorm write: NaN not 0 (passes)', '    if (std::isnan(value)) return 0u;\n    const double f', '    const double f'),
    ('9 snorm read: no max with -1', 'return float(std::max(double(value) / double((int64_t(1) << (bits - 1u)) - 1), -1.0));', 'return float(double(value) / double((int64_t(1) << (bits - 1u)) - 1));'),
    ('9 snorm write: -1 as -128', 'const double r = std::clamp(double(value), -1.0, 1.0) * double((int64_t(1) << (bits - 1u)) - 1);', 'const double r = std::clamp(double(value), -1.0, 1.0) * double(int64_t(1) << (bits - 1u));'),
    ('9 snorm write: NaN not 0', '    if (std::isnan(value)) return 0;\n    const double r', '    const double r'),
    # Step 10: small floats
    ('10 read: bias 16', 'const int bias = int(1u << (e - 1u)) - 1;\n    const bool negative', 'const int bias = int(1u << (e - 1u));\n    const bool negative'),
    ('10 read: denormal as normal', 'if (exponent == 0u) v = std::ldexp(double(mantissa) / double(1u << m), 1 - bias);', 'if (exponent == 0u) v = std::ldexp(1.0 + double(mantissa) / double(1u << m), 1 - bias);'),
    ('10 read: no infinity', 'else if (exponent == emax) v = mantissa == 0u ? INFINITY : NAN;', 'else if (false) v = 0.0;'),
    ('10 read: sign ignored', 'return float(negative ? -v : v);', 'return float(v);'),
    ('10 write: truncated', 'const double mant = std::nearbyint((fr * 2.0 - 1.0) * double(1u << m));', 'const double mant = std::floor((fr * 2.0 - 1.0) * double(1u << m));'),
    ('10 write: no overflow to infinity', 'if ((field >> m) >= emax) return sign | (emax << m);', 'if (false) return sign;'),
    ('10 write: denormals flushed', 'field = uint64_t(std::nearbyint(a / std::ldexp(1.0, 1 - bias) * double(1u << m)));', 'field = 0u;'),
    ('10 write: unsigned negative kept', 'if (!hasSign && (value < 0.0f || std::signbit(value))) return 0u;', 'if (false) return 0u;'),
    ('10 write: NaN written as infinity', 'if (std::isnan(value)) return sign | (emax << m) | (1u << (m - 1u));', 'if (std::isnan(value)) return sign | (emax << m);'),
    ('10 write: -0 loses its sign', 'if (a == 0.0) return sign;', 'if (a == 0.0) return 0u;'),
    ('10 write: no carry into the exponent', 'field = (uint64_t(biased) << m) + uint64_t(mant);',
     'field = (uint64_t(biased) << m) + std::min(uint64_t(mant), uint64_t((1u << m) - 1u));'),
    # Step 11: the components of a texel
    ('11 packed: first in the low bits', '        for (uint32_t i = f.componentCount; i-- > 0u;)\n        {\n            out[i]', '        for (uint32_t i = 0; i < f.componentCount; ++i)\n        {\n            out[i]'),
    ('11 read: big-endian', 'for (size_t i = 0; i < n; ++i) v |= uint64_t(std::to_integer<uint8_t>(b[at + i])) << (8u * i);', 'for (size_t i = 0; i < n; ++i) v |= uint64_t(std::to_integer<uint8_t>(b[at + i])) << (8u * (n - 1u - i));'),
    ('11 not packed: offset not advanced', '        out[i] = ReadLittle(texel, at, n);\n        at += n;', '        out[i] = ReadLittle(texel, at, n);'),
    ('11 no guard for a short or compressed texel (passes)', 'if (f.compressed || texel.size() < f.blockBytes) return out;', 'if (false) return out;'),
    # Step 12: a texel, decoded
    ('12 refuse: unknown format as InvalidArgument', 'if (f == nullptr) return Error(ErrorCode::NotSupported, "the format table has no "', 'if (f == nullptr) return Error(ErrorCode::InvalidArgument, "the format table has no "'),
    ('12 refuse: compressed let through', 'if (f->compressed) return Error(ErrorCode::NotSupported', 'if (false) return Error(ErrorCode::NotSupported'),
    ('12 refuse: shared exponent let through', 'if (f->format == VK_FORMAT_E5B9G9R9_UFLOAT_PACK32) return Error', 'if (false) return Error'),
    ('12 refuse: fixed point let through', 'if (f->format == VK_FORMAT_R16G16_S10_5_NV) return Error', 'if (false) return Error'),
    ('12 refuse: padded let through', "if (j < name.size() && name[j] == 'X') return Error", "if (false) return Error"),
    ('12 refuse: any X in the name taken for padding', '    for (size_t i = 0; i + 2 < name.size(); ++i)   // R10X6',
     '    if (name.find(\'X\', 10) != std::string::npos) return Error(ErrorCode::NotSupported, name + " pads its components");\n    for (size_t i = 0; i + 2 < name.size(); ++i)   // R10X6'),
    ('12 refuse: 64-bit ints let through', 'if (f->components[i].bits == 64u && n != NumericFormat::Sfloat)', 'if (false)'),
    ('12 refuse: depth-stencil let through', 'if (depthBits != 0u && stencil)', 'if (false)'),
    ('12 refuse: depth aspect unnamed', '(depthBits == 16u ? "VK_FORMAT_D16_UNORM" : depthBits == 24u ? "VK_FORMAT_X8_D24_UNORM_PACK32" : "VK_FORMAT_D32_SFLOAT")', '"its own format"'),
    ('12 decode: wrong size taken', 'if (texel.size() != f->blockBytes)\n        return Error(ErrorCode::InvalidArgument', 'if (texel.size() < f->blockBytes)\n        return Error(ErrorCode::InvalidArgument'),
    ('12 decode unorm: through UnormToFloat', 'case NumericFormat::Unorm: x = double(v) / double(Mask(c.bits)); break;', 'case NumericFormat::Unorm: x = double(UnormToFloat(uint32_t(v), c.bits)); break;'),
    ('12 srgb: alpha decoded too', 'if (c.name != \'A\') x = DecodeSrgb(x); break;', 'x = DecodeSrgb(x); break;'),
    ('12 srgb: not decoded', 'case NumericFormat::Srgb: x = double(v) / double(Mask(c.bits)); if (c.name != \'A\') x = DecodeSrgb(x); break;', 'case NumericFormat::Srgb: x = double(v) / double(Mask(c.bits)); break;'),
    ('12 decode snorm: no max with -1', 'case NumericFormat::Snorm: x = std::max(double(SignExtend(v, c.bits)) / double(Mask(c.bits - 1u)), -1.0); break;',
     'case NumericFormat::Snorm: x = double(SignExtend(v, c.bits)) / double(Mask(c.bits - 1u)); break;'),
    ('12 sint: not sign-extended', 'case NumericFormat::Sint: x = double(SignExtend(v, c.bits)); break;', 'case NumericFormat::Sint: x = double(v); break;'),
    ('12 decode ufloat: every one read as 11 bits', 'case NumericFormat::Ufloat: x = SmallFloatToFloat(uint32_t(v), 5u, c.bits - 5u, false); break;',
     'case NumericFormat::Ufloat: x = SmallFloatToFloat(uint32_t(v), 5u, 6u, false); break;'),
    ('12 slot: by position', 't.rgba[Slot(c.name)] = x;', 't.rgba[i] = x;'),
    ('12 decode: missing alpha not 1', 'const std::array<uint64_t, 4> raw = ExtractComponents(*f, texel);\n    TexelValue t;',
     'const std::array<uint64_t, 4> raw = ExtractComponents(*f, texel);\n    TexelValue t;\n    t.rgba = {0.0, 0.0, 0.0, 0.0};'),
    # Step 13: a texel, encoded
    ('13 encode: no refusals', 'if (auto e = Unsupported(format, f)) return *e;\n    std::array<uint64_t, 4> raw{};',
     'if (f == nullptr) return Error(ErrorCode::NotSupported, std::string("no such format"));\n    std::array<uint64_t, 4> raw{};'),
    ('13 encode unorm: truncated', 'case NumericFormat::Unorm: v = std::isnan(x) ? 0u : uint64_t(std::floor(std::clamp(x, 0.0, 1.0) * top + 0.5)); break;', 'case NumericFormat::Unorm: v = std::isnan(x) ? 0u : uint64_t(std::clamp(x, 0.0, 1.0) * top); break;'),
    ('13 encode srgb: not encoded', 'v = uint64_t(std::floor((c.name == \'A\' ? l : EncodeSrgb(l)) * top + 0.5));', 'v = uint64_t(std::floor(l * top + 0.5));'),
    ('13 encode unorm: NaN not 0 (passes)', 'case NumericFormat::Unorm: v = std::isnan(x) ? 0u : uint64_t(', 'case NumericFormat::Unorm: v = false ? 0u : uint64_t('),
    ('13 encode snorm: -1 as -128', 'const double h = double(Mask(c.bits - 1u));', 'const double h = double(uint64_t(1) << (c.bits - 1u));'),
    ('13 encode sint: no clamp', 'v = uint64_t(int64_t(std::isnan(x) ? 0.0 : std::clamp(std::nearbyint(x), lo, hi)));', 'v = uint64_t(int64_t(std::isnan(x) ? 0.0 : std::nearbyint(x)));'),
    ('13 encode uint: no clamp', 'case NumericFormat::Uint: v = std::isnan(x) ? 0u : uint64_t(std::clamp(std::nearbyint(x), 0.0, top)); break;', 'case NumericFormat::Uint: v = std::isnan(x) ? 0u : uint64_t(std::nearbyint(std::max(x, 0.0))); break;'),
    ('13 encode sfloat 64: a float\'s bits', ': std::bit_cast<uint64_t>(x);', ': uint64_t(std::bit_cast<uint32_t>(float(x)));'),
    ('13 encode: unused bits of a packed word set', 'uint64_t word = 0;\n        uint32_t shift = 0u;\n        for (uint32_t i = f->componentCount;',
     'uint64_t word = uint64_t(0xFF) << (f->packedBits - 8u);\n        uint32_t shift = 0u;\n        for (uint32_t i = f->componentCount;'),
    ('13 encode packed: no mask', 'word |= (raw[i] & Mask(f->components[i].bits)) << shift;', 'word |= raw[i] << shift;'),
    ('13 encode packed: first in low bits', '        for (uint32_t i = f->componentCount; i-- > 0u;)\n        {\n            word |=', '        for (uint32_t i = 0; i < f->componentCount; ++i)\n        {\n            word |='),
    ('13 encode not packed: offset not advanced', '        WriteLittle(out, at, n, raw[i]);\n        at += n;', '        WriteLittle(out, at, n, raw[i]);'),
    ('13 encode: by position', 'const double x = value.rgba[Slot(c.name)];', 'const double x = value.rgba[i];'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

F = C / 'frg'
W = Path(tempfile.mkdtemp())
shutil.copytree(F / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FLAGS = ['-std=c++20', '-O1', '-I', str(W / 'include'), '-I', str(F / 'third_party'), '-I', str(F / 'tests'), '-DFRG_HAS_SHADERC=1']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []
for t in ('TestMain.cpp', 'TestCraft.cpp', 'Test49Formats.cpp'):          # compiled once, before the loop
    o = W / (t[:-4] + '.o')
    subprocess.run(['g++', *FLAGS, '-c', str(F / 'tests' / t), '-o', str(o)], check=True)
    TESTS.append(str(o))


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=str(F))
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', [l for l in (e.stderr or '').splitlines() if 'error' in l][:2]
    b = subprocess.run(['g++', *TESTS, *objs, '-lshaderc', '-o', str(W / 't'), '-pthread', '-lvulkan'], capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', [l for l in b.stderr.splitlines() if 'error' in l or 'undefined' in l][:2]
    r = subprocess.run([str(W / 't'), '-r=plain'], cwd=F, capture_output=True, text=True, env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), None)
    failed = [l.strip() for l in lines if l.strip().startswith('FAILED')]
    if passing is None: return f'CRASHED (exit {r.returncode})', failed or [f'CRASHED (exit {r.returncode})']
    return passing, failed


p, f = run(REF)
print(f'{"unchanged":50s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    verdict = 'BUILD FAILED' if p == 'BUILD FAILED' else 'CAUGHT' if f else 'MISSED'
    print(f'{name:50s} {verdict} {p.split(".")[0] if verdict != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(F)), ignore_errors=True)   # this run's objects
print("(unorm write: NaN not 0 cannot be caught here: converting a NaN to an integer is undefined in C++, and on the "
      "course's x86-64 machine it gives 0, the answer the check asks for.)")
