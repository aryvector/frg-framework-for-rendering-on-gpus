// Step 8's hint, measured: PcgHash written with an auto state and 2891336453 without its u, against the uint32_t one.
//     python literal.py > literal.out      (in a shell where cl runs: a VS Developer prompt)
#include <cstdint>
#include <cstdio>
#include <initializer_list>

uint32_t Right(uint32_t input) {
    const uint32_t state = input * 747796405u + 2891336453u;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

uint32_t BothAuto(uint32_t input) {                      // the trap: no u, and the state and the word auto
    const auto state = input * 747796405u + 2891336453;
    const auto word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return uint32_t((word >> 22u) ^ word);
}

uint32_t StateAuto(uint32_t input) {                     // the mutation's form: the state auto, the word uint32_t
    const auto state = input * 747796405u + 2891336453;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

int main() {
    const auto state = 0u * 747796405u + 2891336453;
    std::printf("bytes: 2891336453 %zu, 2891336453u %zu, an auto state without the u %zu\n",
                sizeof(2891336453), sizeof(2891336453u), sizeof(state));
    for (uint32_t i : {0u, 1u, 2u})
        std::printf("PcgHash(%u): uint32_t with u %u; state and word auto, no u %u; state auto, no u, word uint32_t %u\n",
                    i, Right(i), BothAuto(i), StateAuto(i));
}
