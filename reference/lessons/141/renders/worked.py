#!/usr/bin/env python3
"""Lesson 141, Part 1: the numbers Steps 1 to 4 and the weights figure work out by hand, worked out here (python3 worked.py > worked.out).
The floor: f = 0.5 (n + 2) / (2 pi) cos^n about the normal, the lobe's pdf (n + 1) / (2 pi) cos^n; the light a cone of
radius thetaMax, its pdf uniform over the cone, 1 / (2 pi (1 - cos thetaMax))."""
import math
c5 = math.cos(math.radians(5.0))
# Top row: the 5-degree sun, L_e 40, n 4.
p_hit = 1.0 - c5 ** 5
print(f"top: a lobe direction lands in the sun with chance 1 - cos(5 deg)^5 = {p_hit:.5f} ({100 * p_hit:.1f}%)")
print(f"top: it brings back f L_e cos / pdf = 0.5 x 6/5 x 40 x cos = {0.5 * 6 / 5 * 40:.0f} x cos")
p_light_top = 1.0 / (2 * math.pi * (1 - c5)); p_lobe_top = 5 / (2 * math.pi)
print(f"top: the light's pdf in the sun {p_light_top:.1f}; the lobe's at most {p_lobe_top:.2f}; the light's share at least {p_light_top / (p_light_top + p_lobe_top):.3f}")
miss = (1 - p_hit) ** 32
two = 1 - miss - 32 * p_hit * (1 - p_hit) ** 31
print(f"top: 32 lobe directions all miss: {100 * miss:.1f}%; two or more hit: {100 * two:.1f}%")
print(f"the light's pdf over the hemisphere, 1 / (2 pi), is 1 / (1 - cos 5 deg) = {1 / (1 - c5):.1f} times too small")
# Bottom row: the 60-degree light, L_e 1, n 256.
p_lobe_bot = 257 / (2 * math.pi); p_light_bot = 1.0 / (2 * math.pi * (1 - math.cos(math.radians(60))))
print(f"bottom: the lobe's pdf at its top {p_lobe_bot:.1f}; the light's {p_light_bot:.3f}; the lobe's share there {p_lobe_bot / (p_lobe_bot + p_light_bot):.3f}")
print(f"bottom: a light direction brings back 0.5 x 258/(2 pi) x cos^257 / (1/pi) = {0.5 * 258 / 2:.1f} x cos^257")
edge = math.degrees(math.acos((1 / 64.5) ** (1 / 257)))
frac = (1 - math.cos(math.radians(edge))) / (1 - math.cos(math.radians(60)))
print(f"bottom: 64.5 cos^257 is above 1 within {edge:.2f} degrees of the normal, {100 * frac:.1f}% of the light's directions")
def share(deg):
    pl = p_lobe_bot * math.cos(math.radians(deg)) ** 256
    return pl / (pl + p_light_bot)
equal = math.degrees(math.acos((p_light_bot / p_lobe_bot) ** (1 / 256)))
print(f"bottom: the two pdfs equal at {equal:.2f} degrees; the lobe's share at 15 degrees {100 * share(15):.2f}%")
