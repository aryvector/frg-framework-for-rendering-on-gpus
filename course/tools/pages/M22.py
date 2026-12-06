#!/usr/bin/env python3
"""Writes math-weekends/M22-variance-reduction-proved.html. Every number on it was computed by a script first."""
import math, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import D, ROOT, practice, harder, write_maths_page
Svg, Text = D['Svg'], D['Text']
S0, X0, Y0 = 160, 60, 20
parts = []
for cx in range(4):
    for cy in range(4):
        x0, y0 = cx / 4, cy / 4; far = (x0 + 0.25) ** 2 + (y0 + 0.25) ** 2; near = x0 ** 2 + y0 ** 2
        colour = '#C6F6D5' if far <= 1 else ('#FFFFFF' if near >= 1 else '#FEEBC8')
        parts.append(f'<rect x="{X0 + cx * S0 / 4:.1f}" y="{Y0 + S0 - (cy + 1) * S0 / 4:.1f}" width="{S0 / 4:.1f}" height="{S0 / 4:.1f}" fill="{colour}" stroke="#CBD5E0"/>')
parts += [f'<path d="M{X0 + S0},{Y0 + S0} A{S0},{S0} 0 0 0 {X0},{Y0}" fill="none" stroke="#DD6B20" stroke-width="2"/>',
          f'<rect x="{X0}" y="{Y0}" width="{S0}" height="{S0}" fill="none" stroke="#2D3748" stroke-width="1.5"/>',
          Text(260, 50, 'green: always inside — no variance', 12, '#2F855A'), Text(260, 75, 'white: always outside — no variance', 12, '#4A5568'),
          Text(260, 100, 'orange: cut by the edge — all the variance', 12, '#C05621'),
          Text(260, 135, 'one jittered point per cell: only the 7 orange', 12, '#4A5568'), Text(260, 152, 'cells can err, and each only within itself', 12, '#4A5568')]
grid = Svg('m22-strata', 640, 195, *parts)
if D['TOO_WIDE']: raise SystemExit('\n'.join(D['TOO_WIDE']))
S = ['Part one · Importance sampling: the variance, exactly', 'Part two · Multiple importance sampling: why the weights work',
     'Part three · Russian roulette: unbiased, at a price', 'Part four · Stratification: removing the variance between cells', 'Problems', 'Harder problems']
Q = [("Write the variance of the estimator f / p for one sample.", "∫ f² / p − I², with I = ∫ f. It is zero exactly when p is proportional to f (for f that does not change sign)."),
     ("Why do the balance heuristic's weights keep MIS unbiased?", "For every direction they add up to one: p₁ / (p₁ + p₂) + p₂ / (p₁ + p₂) = 1. So between the strategies each direction's contribution is counted exactly once."),
     ("What variance does Russian roulette add to a sample worth c, surviving with probability p?", "c² (1 − p) / p: a quarter of c² at p = 0.8, c² at p = 0.5, nine times c² at p = 0.1."),
     ("Why can stratification never make the variance larger, for one point per cell?", "The law of total variance splits the variance into the part within cells and the part between them. One point per cell removes the between-cells part entirely and keeps the within-cells part — so it can only lose variance.")]
H = [("Prove", "Show that MIS with any weights w₁, w₂ that add up to one for every direction is unbiased.",
      "Write the expected value of w₁ f / p₁ over directions drawn from p₁, and the same for strategy 2, as integrals.",
      "E[w₁ f / p₁] = ∫ w₁ f / p₁ × p₁ = ∫ w₁ f, and likewise ∫ w₂ f. Their sum is ∫ (w₁ + w₂) f = ∫ f. The only condition used is that the weights sum to one where f is not zero — the balance and power heuristics both satisfy it, which is why both are unbiased and differ only in variance."),
     ("Compute", "Find the variance of estimating ∫ cos² θ dω with cosine-weighted directions, p = cos θ / π.",
      "∫ f² / p = ∫ cos⁴ θ × π / cos θ dω = π ∫ cos³ θ dω; Maths day M21 gives ∫ cos³ = 2π / 4.",
      "π × 2π / 4 − (2π / 3)² = π² / 2 − 4π² / 9 = π² / 18 = 0.548. Measured over two million samples: 0.5483. The uniform pdf gives 16π² / 45 = 3.509 — 6.4 times more, which is Lesson 135's 6.4."),
     ("Why", "The pdf (1 − cos θ) / π is valid, and the estimate it gives is unbiased. Why is it a disaster?",
      "Look at f / p as the direction approaches the normal.",
      "f is largest at the normal and p goes to zero there, so f / p grows without bound: ∫ f² / p diverges, and the variance is infinite. Averages still converge — measured, 2.098 against 2.094 — but the variance estimate never settles (254 over a million samples, 178 over two million) and single samples reach 10,849. Renderers guard against it by mixing in a little of a pdf that is never zero where f might not be: a defensive mixture."),
     ("Measure", "In Lesson 142's furnace every path survives each step with 0.8 and returns E times its length. Predict the variance of one path's value, and compare with Lesson 142.",
      "A path's length N is geometric: each step it ends with 0.2. The variance of such a count is (1 − s) / s² with s = 0.2.",
      "E² × 0.8 / 0.04 = 0.01 × 20 = 0.200. Lesson 142 measured a spread of 0.447 per path — squared, 0.200.")]
write_maths_page(22, 'variance-reduction-proved', 'Variance reduction proved', '&#128208;', 6, 2, S, (ROOT / 'tools/pages/M22.body.html').read_text(),
                 {'GRID': grid, 'QA': practice(Q), 'HARD': harder(H)})
