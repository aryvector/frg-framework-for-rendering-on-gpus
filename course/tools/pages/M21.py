#!/usr/bin/env python3
"""Writes math-weekends/M21-integration-over-the-sphere.html. Every number on it was computed by a script first (the
tables' Monte Carlo figures with 1,000,000 directions, seed 21)."""
import math, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import D, ROOT, practice, harder, write_maths_page
Svg, Text = D['Svg'], D['Text']
R, CY = 150, 175
parts = [f'<path d="M{300 - R},{CY} A{R},{R} 0 0 1 {300 + R},{CY}" fill="none" stroke="#A0AEC0" stroke-width="1.5"/>',
         f'<line x1="{300 - R - 20}" y1="{CY}" x2="{300 + R + 20}" y2="{CY}" stroke="#2D3748" stroke-width="2"/>',
         f'<line x1="300" y1="{CY}" x2="300" y2="{CY - R - 12}" stroke="#2D3748" stroke-width="1" stroke-dasharray="4 3"/>',
         Text(300, CY - R - 16, 'the normal (the pole)', 11, '#718096', 'middle')]
for deg, colour in ((10, '#2B6CB0'), (80, '#DD6B20')):
    t = math.radians(deg); y = CY - R * math.cos(t); half = R * math.sin(t)
    parts.append(f'<line x1="{300 - half:.1f}" y1="{y:.1f}" x2="{300 + half:.1f}" y2="{y:.1f}" stroke="{colour}" stroke-width="4"/>')
    label = f'{deg} degrees from the pole: a ring {2 * math.sin(t):.2f} across'
    parts.append(Text(round(300 + half + 8), round(y + 4), label, 12, colour) if deg == 10 else Text(300, round(y - 9), label, 12, colour, 'middle'))
parts.append(Text(300, 200, 'equal steps in theta sweep out very unequal rings: that is the sin(theta) in d omega', 12, '#4A5568', 'middle'))
rings = Svg('m21-rings', 700, 210, *parts)
if D['TOO_WIDE']: raise SystemExit('\n'.join(D['TOO_WIDE']))
S = ['Part one · Solid angle', 'Part two · dω, in coordinates', 'Part three · The integrals Part 6 uses', 'Part four · From area to solid angle', 'Problems', 'Harder problems']
Q = [("How much solid angle does the whole sphere cover? A hemisphere?", "4π and 2π steradians: the area each covers on a sphere of radius 1."),
     ("Why does dω = sin θ dθ dφ carry the sin θ?", "A band of directions at angle θ from the pole is a ring of circumference 2π sin θ: tiny near the pole, widest at the horizon. The same dθ covers very different amounts of sphere."),
     ("A disc light of radius 1 at distance 5: how far off is πr²/d²?", "3.0% too high: 0.1257 against the exact 0.1220. At distance 1 it is 71% too high; at 20, 0.2%."),
     ("You pick a point on a light with pdf p_A over its area. What is the pdf over solid angle?", "p_A × d² / cos θ′, where d is the distance to the point and θ′ the angle between the light's normal and the direction back: a far or tilted piece of light covers little solid angle, so the same area-pdf is a larger solid-angle pdf.")]
H = [("Debug", "You draw θ uniformly in [0, π/2] and φ uniformly, and estimate ∫ cos θ dω by averaging cos θ × 2π — the uniform hemisphere's 1 / pdf. You get 4.0, not π. What is wrong?",
      "Is θ-uniform the same distribution as uniform over the hemisphere? Look at Part two.",
      "The directions are not uniform over the hemisphere, so 2π is not their 1 / pdf. θ-uniform piles up near the pole, where cos θ is large: the average of cos θ becomes 2/π, and 2π × 2/π = 4 — 27% too high. Their true pdf over solid angle is 1 / ((π/2) × 2π × sin θ), and dividing by that gives π."),
     ("Why", "The table in Part four says a 1 × 1 square at distance 0.5 covers exactly 2.0944 sr = 2π/3. Why that number?",
      "At distance 0.5 the square is one face of a cube of side 1, seen from the cube's centre.",
      "A cube has six identical faces and, seen from its centre, they cover the whole sphere with no overlap: each covers 4π / 6 = 2π/3. The formula and the Monte Carlo estimate both land on it — a free check that the measure is right."),
     ("Estimate", "The sun covers 6.8 × 10⁻⁵ sr. If a path tracer picks uniform directions over the hemisphere, how many does it take, on average, to hit the sun once?",
      "The chance of one direction hitting it is its solid angle over the hemisphere's.",
      "2π / 6.8 × 10⁻⁵ ≈ 92,375 directions per hit — and every hit brings back the sun's enormous radiance: a firefly. That is why lights are sampled on their own (Lesson 140), with Part four's change of measure turning a point on the light into a pdf over directions."),
     ("Measure", "Estimate ∫ cos⁶⁴ θ dω with 1,000,000 uniform directions, and compare its relative error with ∫ cos θ dω's.",
      "Standard error over the estimate, for each.",
      "On the course's run: cos gave 3.1438 ± 0.0018 (0.06% of the answer); cos⁶⁴ gave 0.0975 ± 0.0006 against 0.0967 (0.6%) — ten times the relative error from the same samples, because almost all of them land where cos⁶⁴ is nearly zero. Lesson 137 in one line: a peaked integrand wants its samples where the peak is.")]
write_maths_page(21, 'integration-over-the-sphere', 'Measure and integration over the sphere', '&#127760;', 6, 1, S,
                 (ROOT / 'tools/pages/M21.body.html').read_text(), {'RINGS': rings, 'QA': practice(Q), 'HARD': harder(H)})
