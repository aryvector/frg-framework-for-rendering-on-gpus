// Lesson 47, Step 12: the answer's two lines that tell a missing file from an unreadable one (Pipeline.cpp, FromFile),
// copied, so they can run as a user other than root (the tests run as root, who can open every file).
//   bash perm47.sh > perm47.out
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
            std::printf("  %s: %s\n", path.filename().c_str(), why);
        }
        else
            std::printf("  %s: opened\n", path.filename().c_str());
    }
}
