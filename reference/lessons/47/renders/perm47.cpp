// Lesson 47, Step 12: the answer's lines that tell a missing file from one that is there and does not open
// (Pipeline.cpp, FromFile), copied, so they can run on a file whose reading is denied: no test makes such a file.
//   python perm47.py > perm47.out
#include <cstdio>
#include <filesystem>
#include <fstream>

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i)
    {
        const std::filesystem::path path = argv[i];
        std::ifstream in(path, std::ios::binary);
        if (!in)
        {
            std::error_code ignored;
            const char* why = std::filesystem::exists(path, ignored) ? "could not be read" : "does not exist yet";
            std::printf("  %s: %s\n", path.filename().string().c_str(), why);
        }
        else
            std::printf("  %s: opened\n", path.filename().string().c_str());
    }
}
