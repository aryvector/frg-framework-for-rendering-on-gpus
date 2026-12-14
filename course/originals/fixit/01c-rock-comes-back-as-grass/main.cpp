// main.cpp - given. Loads three different textures and one of them again, and checks what comes back.
#include "TextureCache.hpp"

#include <cstdio>

int main()
{
    TextureCache cache;
    const GpuTexture grass = cache.Load("grass.png");
    const GpuTexture rock  = cache.Load("rock.png");
    const GpuTexture sand  = cache.Load("sand.png");
    const GpuTexture again = cache.Load("grass.png");

    std::printf("grass %u, rock %u, sand %u, grass again %u; textures in the cache: %zu\n",
                grass.Id(), rock.Id(), sand.Id(), again.Id(), cache.Size());
    const bool ok = grass.Id() != rock.Id() && rock.Id() != sand.Id() && grass.Id() != sand.Id()
                    && again.Id() == grass.Id() && cache.Size() == 3;
    std::printf(ok ? "PASS\n" : "FAIL: three different files must give three textures, and grass again the same one\n");
    return ok ? 0 : 1;
}
