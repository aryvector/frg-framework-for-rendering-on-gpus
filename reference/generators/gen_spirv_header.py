#!/usr/bin/env python3
"""Writes a test header that embeds SPIR-V, each array under the GLSL it was compiled from, as Test21Spirv.hpp does.
    gen_spirv_header.py OUT.hpp NAMESPACE TITLE SHADER [SHADER ...]
Each shader is compiled with glslangValidator -V --target-env vulkan1.3, as shadertool and CompileGlsl target."""
import pathlib, subprocess, sys, tempfile
out, ns, title, shaders = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]
parts = [f'''/**
 * @file    {pathlib.Path(out).name}
 * @brief   {title}
 * @details Written by the maintainers' gen_spirv_header.py: each array compiled with glslangValidator -V
 *          --target-env vulkan1.3 from the GLSL quoted above it, so the tests need no shader compiler to run.
 */
#pragma once
#include <cstdint>

namespace {ns} {{
''']
for s in shaders:
    p = pathlib.Path(s)
    with tempfile.TemporaryDirectory() as t:
        spv = pathlib.Path(t) / 'x.spv'
        subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(p), '-o', str(spv)], check=True, capture_output=True)
        b = spv.read_bytes()
    words = [int.from_bytes(b[k:k + 4], 'little') for k in range(0, len(b), 4)]
    name = 'k_' + p.stem + '_' + p.suffix[1:]
    parts.append(f'// {p.name}:\n' + ''.join(f'//   {line}\n' for line in p.read_text().rstrip('\n').splitlines()))
    rows = [', '.join(f'0x{w:08x}u' for w in words[k:k + 8]) for k in range(0, len(words), 8)]
    parts.append(f'inline constexpr uint32_t {name}[] = {{\n    ' + ',\n    '.join(rows) + ',\n};\n\n')
parts.append(f'}} // namespace {ns}\n')
pathlib.Path(out).write_text(''.join(parts))
