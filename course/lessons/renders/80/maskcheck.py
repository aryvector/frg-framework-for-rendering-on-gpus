"""Lesson 80, Step 7: masking only the difference of two timestamps gives the same number as masking both first.
    python3 maskcheck.py > maskcheck.out
For n valid bits, ((end - begin) mod 2^64) & mask is compared with (((end & mask) - (begin & mask)) mod 2^64) & mask
on random 64-bit pairs (a fixed seed, so a rerun prints the same), and on the five pairs of Test80Timestamps.cpp."""
import random
random.seed(80)
W = 2**64 - 1
def both(b, e, m): return (((e & m) - (b & m)) & W) & m
def last(b, e, m): return ((e - b) & W) & m
total = 0
for n in (1, 32, 36, 48, 63, 64):
    m = (1 << n) - 1
    for _ in range(100000):
        b, e = random.getrandbits(64), random.getrandbits(64)
        assert both(b, e, m) == last(b, e, m), (n, b, e)
    total += 100000
    print(f'{n:2d} valid bits: 100000 random pairs, the two ways equal on every one')
top36 = (1 << 36) - 1
for n, b, e, want in ((32, 4207474416, 111043540, 198536420), (36, top36 - 100, 50, 151), (32, 0, 0xF0000000, 4026531840),
                      (64, W - 9, 5, 15), (32, 0xFFFFFFFF00000064, 0xAAAAAAAA000000C8, 100)):
    m = (1 << n) - 1
    assert both(b, e, m) == last(b, e, m) == want, (n, b, e, both(b, e, m), last(b, e, m))
    print(f'{n:2d} valid bits: {b} to {e}: {want} both ways')
print(f'{total} random pairs in all')
