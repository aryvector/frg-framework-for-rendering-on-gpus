// fc-match stand-in for Windows (FRG maintainer tools only): answers "fc-match -f %{file} FAMILY" as Ubuntu 24.04's
// fontconfig did on the Linux machine, from the copies in work/toolchain/fonts (beside this program's bin/ folder).
// Other uses are refused. Built by maintainer/setup.ps1.
// Measured 3 Dec 2026: sans-serif = Noto Sans (Ubuntu fonts-noto-core 20201225-2) laid out by HarfBuzz gives the Linux
// check_diagrams result (0 faults on 179 pages); DejaVu Sans gives 114. Monospace: DejaVu Sans Mono 2.37 (no page
// distinguishes it yet).
#include <windows.h>
#include <cstdio>
#include <string>
int main(int argc, char** argv) {
    if (argc != 4 || std::string(argv[1]) != "-f" || std::string(argv[2]) != "%{file}") {
        std::fprintf(stderr, "fc-match stand-in: only -f %%{file} FAMILY\n"); return 2;
    }
    char exe[MAX_PATH * 2];
    const DWORD n = GetModuleFileNameA(nullptr, exe, sizeof exe);
    if (n == 0 || n >= sizeof exe) { std::fprintf(stderr, "fc-match stand-in: cannot find itself\n"); return 2; }
    std::string dir(exe, n);
    for (char& c : dir) if (c == '\\') c = '/';
    dir = dir.substr(0, dir.rfind('/'));                  // .../toolchain/bin
    dir = dir.substr(0, dir.rfind('/')) + "/fonts/";      // .../toolchain/fonts/
    const std::string family = argv[3];
    if (family == "sans-serif") std::printf("%sNotoSans-Regular.ttf", dir.c_str());
    else if (family == "monospace") std::printf("%sDejaVuSansMono.ttf", dir.c_str());
    else { std::fprintf(stderr, "fc-match stand-in: unknown family %s\n", family.c_str()); return 2; }
}
