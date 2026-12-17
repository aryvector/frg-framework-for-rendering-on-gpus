"""Lesson 105's measurements, in plain Vulkan: measure105.cpp built with cl and run on layers.bin, the measured frame
(128 bytes, beside this file; written from the bytes below where it is missing). The frames shown on the page are
written beside it as 105-right.png, 105-count.png, 105-noplane.png, 105-darkened.png and 105-discard.png.
    python make.py > make.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, struct, subprocess, sys, tempfile, zlib, shutil

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's shaderc_shared.dll for the program
LAYERS = ('0700000003000000000080bf000080bfcdcc4c3f0000803f000080bfcdcc4c3f000080bf0000803fcdcc4c3f0000803f0000803f'
          'cdcc4c3f666666bf666666bfcdcc4c3e6666663f9a9919bfcdcc4c3ecdcc4cbe3333733fcdcc4c3e04000000050000000600000000'
          '0000000100000002000000010000000300000002000000')


def png(path, rgba, size, scale):
    """rgba (size x size, 4 bytes a pixel) as an RGB PNG, each pixel a scale x scale square."""
    rows = b''
    for y in range(size):
        line = b''.join(rgba[(y * size + x) * 4:(y * size + x) * 4 + 3] * scale for x in range(size))
        rows += (b'\0' + line) * scale
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', size * scale, size * scale, 8, 2, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))


layers = os.path.join(HERE, 'layers.bin')
if not os.path.isfile(layers):
    with open(layers, 'wb') as f: f.write(bytes.fromhex(LAYERS))
work = tempfile.mkdtemp(prefix='m105-')
exe = os.path.join(work, 'm105.exe')
build = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/O1', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
                        '/I', SDK + '\\Include', os.path.join(HERE, 'measure105.cpp'), '/Fe:' + exe, '/Fo:' + work + '\\',
                        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                       capture_output=True, text=True, errors='replace')
if build.returncode != 0:
    sys.stderr.write(build.stdout + build.stderr)
    sys.exit(1)
run = subprocess.run([exe, layers, work], capture_output=True, text=True, errors='replace')
sys.stdout.write(''.join(l + '\n' for l in run.stdout.splitlines() if 'Loader Message' not in l))
sys.stderr.write(''.join(l + '\n' for l in run.stderr.splitlines() if 'Loader Message' not in l))
if run.returncode != 0:
    sys.stderr.write(f'measure105 ended with exit code {run.returncode}\n')
for name in ('right', 'count', 'noplane', 'darkened', 'discard'):
    with open(os.path.join(work, name + '.rgba'), 'rb') as f:
        png(os.path.join(HERE, '105-' + name + '.png'), f.read(), 64, 4)
shutil.rmtree(work, ignore_errors=True)
sys.exit(run.returncode)
