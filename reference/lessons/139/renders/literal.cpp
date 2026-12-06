// Step 8's hint, measured: PcgHash written with an auto state and 2891336453 without its u, against the uint32_t one.
//     g++ -std=c++20 -O1 literal.cpp -o literal && ./literal > literal.out
#include <cstdint>
#include <cstdio>
#include <initializer_list>

uint32_t Right(uint32_t input) {
    const uint32_t state = input * 747796405u + 2891336453u;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

uint32_t Trap(uint32_t input) {
    const auto state = input * 747796405u + 2891336453;    // the trap: no u, so the sum is worked out in 64 bits
    static_assert(sizeof(state) == 8, "the state is 64 bits wide");
    const auto word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return uint32_t((word >> 22u) ^ word);
}

uint32_t TrapWordKept(uint32_t input) {                  // the mutation's form: the state auto, the word uint32_t
    const auto state = input * 747796405u + 2891336453;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

int main() {
    static_assert(sizeof(2891336453) == 8, "2891336453 without its u is a 64-bit number");
    std::printf("sizeof(2891336453) %zu, sizeof(2891336453u) %zu\n", sizeof(2891336453), sizeof(2891336453u));
    for (uint32_t i : {0u, 1u})
        std::printf("PcgHash(%u): uint32_t with u %u; state and word auto, no u %u; state auto, no u, word uint32_t %u\n",
                    i, Right(i), Trap(i), TrapWordKept(i));
}
