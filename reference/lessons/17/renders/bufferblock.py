"""Lesson 17, "Where BufferBlock went": one storage buffer, compiled by glslang for Vulkan 1.0 and for Vulkan 1.3, and
the 1.0 module's text assembled again as SPIR-V 1.4.
    python bufferblock.py > bufferblock.out
Run on Windows 11 with the Vulkan SDK 1.4.357's glslangValidator 16.4.0, spirv-dis, spirv-as and spirv-val. Writes
nothing outside a temporary folder, which it removes."""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.stdout.reconfigure(newline='\n')
B = Path(tempfile.mkdtemp(prefix='bufferblock-'))


def run(*args):
    r = subprocess.run([str(a) for a in args], capture_output=True, text=True, errors='replace', cwd=B)
    return (r.stdout + r.stderr).replace(str(B) + '\\', '').replace(B.as_posix() + '/', '')


def grep(pattern, text):
    for line in text.splitlines():
        if re.search(pattern, line): print(line)


(B / 'bb.comp').write_text('#version 450\nlayout(set = 0, binding = 0) buffer B { uint v[]; } b;\n'
                           'void main() { b.v[0] = 1u; }\n')
print('== the shader')
print((B / 'bb.comp').read_text(), end='')
print('== glslangValidator -V --target-env vulkan1.0')
run('glslangValidator', '-V', '--target-env', 'vulkan1.0', 'bb.comp', '-o', 'bb10.spv')
grep(r'Version|BufferBlock|OpVariable .*(Uniform|StorageBuffer)', run('spirv-dis', '--raw-id', '--no-color', 'bb10.spv'))
print('== glslangValidator -V --target-env vulkan1.3')
run('glslangValidator', '-V', '--target-env', 'vulkan1.3', 'bb.comp', '-o', 'bb13.spv')
grep(r'Version|Block$|OpVariable .*(Uniform|StorageBuffer)', run('spirv-dis', '--raw-id', '--no-color', 'bb13.spv'))
print('== the 1.0 module\'s text, assembled as SPIR-V 1.4 (spirv-as --target-env spv1.4), then spirv-val --target-env spv1.4')
(B / 'bb.spvasm').write_text(run('spirv-dis', '--no-color', 'bb10.spv'))
print(run('spirv-as', '--target-env', 'spv1.4', 'bb.spvasm', '-o', 'bb14.spv'), end='')
grep('Version', run('spirv-dis', '--no-color', 'bb14.spv'))
print(run('spirv-val', '--target-env', 'spv1.4', 'bb14.spv'), end='')
shutil.rmtree(B, ignore_errors=True)
