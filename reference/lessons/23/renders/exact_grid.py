"""Lesson 23, Step 13: the answer's BresenhamLine against the diamond-exit rule worked in exact fractions, for every line
between two pixel centres of a 7 by 7 grid (49 x 49 = 2,401 lines, a line from a centre to itself included).
    python exact_grid.py <course folder> > exact_grid.out      (in a prompt where cl runs: a Developer Command Prompt)
The answer's LinesAndPoints.cpp (its //@@ markers are comments to the compiler) is compiled with a small driver that
prints BresenhamLine's pixels for each line, by cl with TestEngine.bat's flags (/std:c++20 /EHsc /W3 ...), in a
temporary folder. Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools); no GPU is used. It reads the
maintainer's answer, so it does not ship (renders/.noship); exact_grid.out ships. The rule, from the specification's Rasterization chapter ("Bresenham Line
Segment Rasterization"): a pixel is produced when the segment, both ends moved by (-e, -e*e), passes through the diamond
|x - xf| + |y - yf| < 1/2 around the pixel's centre, unless the moved end point lies inside that diamond. The distance
along the segment is convex and piecewise linear, so its least value is at an end or where the segment crosses the
centre's row or column: those few values of t are enough. Run for two values of e."""
import os, subprocess, sys, tempfile
from fractions import Fraction as F
from pathlib import Path
C = Path(sys.argv[1]); HERE = Path(__file__).resolve().parent
DRIVER = r'''
#include <Rasterizer/LinesAndPoints.hpp>
#include <cstdio>
int main()
{
    for (int i = 0; i < 49; ++i)
        for (int j = 0; j < 49; ++j)
        {
            const FRG::Rasterizer::Pixel a{i % 7, i / 7}, b{j % 7, j / 7};
            std::printf("%d %d %d %d:", a.x, a.y, b.x, b.y);
            for (const FRG::Rasterizer::Pixel& p : FRG::Rasterizer::BresenhamLine(a, b)) std::printf(" %d,%d", p.x, p.y);
            std::printf("\n");
        }
}
'''
with tempfile.TemporaryDirectory() as w:
    (Path(w) / 'driver.cpp').write_text(DRIVER)
    subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
                    '/I', str(C / 'frg' / 'include'), '/I', str(C / 'frg' / 'src' / 'Rasterizer'),   # its Pch.hpp
                    '/I', os.environ['VULKAN_SDK'] + '\\Include',
                    str(Path(w) / 'driver.cpp'), str(HERE.parent / 'answer' / 'src' / 'Rasterizer' / 'LinesAndPoints.cpp'),
                    '/Fe:d.exe'], cwd=w, check=True, capture_output=True)
    printed = subprocess.run([str(Path(w) / 'd.exe')], check=True, capture_output=True, text=True).stdout.splitlines()

def diamond(a, b, e):
    ax, ay = F(a[0]) + F(1, 2) - e, F(a[1]) + F(1, 2) - e * e
    bx, by = F(b[0]) + F(1, 2) - e, F(b[1]) + F(1, 2) - e * e
    l1 = lambda x, y, fx, fy: abs(x - fx) + abs(y - fy)
    out = set()
    for y in range(-1, 8):
        for x in range(-1, 8):
            fx, fy = F(x) + F(1, 2), F(y) + F(1, 2)
            ts = [F(0), F(1)]
            if bx != ax: ts.append((fx - ax) / (bx - ax))
            if by != ay: ts.append((fy - ay) / (by - ay))
            least = min(l1(ax + t * (bx - ax), ay + t * (by - ay), fx, fy) for t in ts if 0 <= t <= 1)
            if least < F(1, 2) and not l1(bx, by, fx, fy) < F(1, 2):
                out.add((x, y))
    return out

lines = []
for row in printed:
    ends, _, pixels = row.partition(':')
    a0, a1, b0, b1 = map(int, ends.split())
    lines.append(((a0, a1), (b0, b1), [tuple(map(int, p.split(','))) for p in pixels.split()]))
for e in (F(1, 10**4), F(1, 10**7)):
    differ = [(a, b) for a, b, px in lines if set(px) != diamond(a, b, e) or len(set(px)) != len(px)]
    print(f'e = {e}: {len(lines)} lines, {len(differ)} different from the exact diamond-exit rule')
    for a, b in differ[:5]: print(f'  {a} to {b}')
