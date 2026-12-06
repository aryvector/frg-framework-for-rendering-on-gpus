#!/usr/bin/env python3
"""Writes math-weekends/M24-error-analysis.html. The chart's curves are computed here, exactly, from the formulas on the page; every
other number was computed by a script first (fp16 sums on Lesson 153's own data; the filter's MSE simulated to 0.0372 ± 0.0001)."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import D, ROOT, practice, harder, write_maths_page
Svg, Text = D['Svg'], D['Text']
# A step, noise sigma 0.5, a box filter of half-width h: exact bias^2 and variance, averaged over pixels -30..29.
SIG = 0.5; XS = range(-30, 30)
def curve(h):
    n = 2 * h + 1
    b2 = sum(((sum(1.0 if i + k >= 0 else 0.0 for k in range(-h, h + 1)) / n) - (1.0 if i >= 0 else 0.0)) ** 2 for i in XS) / len(XS)
    return b2, SIG * SIG / n
C = [curve(h) for h in range(0, 11)]
best = min(range(11), key=lambda h: sum(C[h]))
assert best == 6 and abs(sum(C[6]) - 0.0372) < 5e-5
X = lambda h: 70 + h * 50; Y = lambda v: 160 - v / 0.10 * 140
def poly(vals, colour, dash=False):
    pts = " ".join(f"{X(h)},{Y(min(v, 0.10)):.1f}" for h, v in enumerate(vals))
    return f'<polyline points="{pts}" fill="none" stroke="{colour}" stroke-width="2"' + (' stroke-dasharray="5 4"' if dash else '') + '/>'
parts = ['<line x1="70" y1="160" x2="570" y2="160" stroke="#A0AEC0"/>', poly([b for b, v in C], '#DD6B20', True), poly([v for b, v in C], '#2B6CB0', True),
         poly([b + v for b, v in C], '#2D3748'), f'<circle cx="{X(best)}" cy="{Y(sum(C[best])):.1f}" r="5" fill="#2F855A"/>',
         Text(X(best), round(Y(sum(C[best]))) - 12, f'least: {2 * best + 1} taps', 11, '#2F855A', 'middle'),
         Text(320, 180, 'half-width h, 0 to 10; the axis stops at 0.10 (one tap: 0.25) — every value exact', 11, '#4A5568', 'middle'),
         Text(80, 206, 'orange dashed: bias²', 11, '#DD6B20'), Text(250, 206, 'blue dashed: variance', 11, '#2B6CB0'), Text(430, 206, 'black: their sum, the MSE', 11, '#2D3748')]
chart = Svg('m24-mse', 640, 214, *parts)
if D['TOO_WIDE']: raise SystemExit('\n'.join(D['TOO_WIDE']))
S = ['Part one · Bias and variance: the error has two parts', 'Part two · Convergence: what more samples cannot fix',
     'Part three · Floating point: rounding with a bound', 'Part four · Tolerances from the noise you measured', 'Problems', 'Harder problems']
Q = [("Write the mean squared error of an estimator in terms of its bias and variance.", "MSE = bias² + variance: E[(X − μ)²] = (E[X] − μ)² + E[(X − E[X])²], the cross term vanishing because E[X − E[X]] = 0."),
     ("Why does a wider filter not always help?", "It divides the noise's variance by the number of taps, but mixes more of the neighbours' true values in: bias² grows. The sum is least at some width — 13 taps for this step, MSE 0.0372."),
     ("What is fp16's unit roundoff, and the bound on a 16-term sum's error?", "2⁻¹¹ = 4.88 × 10⁻⁴; γ₁₆ = 16u / (1 − 16u) = 7.87 × 10⁻³ times the sum of the terms' magnitudes."),
     ("Band C's mean in Lesson 146 had a per-pixel error of 0.088 over 8,192 pixels. What is its standard error?", "0.088 / √8,192 = 9.7 × 10⁻⁴ — 0.38% of the mean. A 2% bias is five of those.")]
H = [("Prove", "Show that MSE = bias² + variance.",
      "Add and subtract E[X] inside (X − μ)², and expand.",
      "(X − μ)² = (X − E[X])² + 2(X − E[X])(E[X] − μ) + (E[X] − μ)². Take expectations: the first term is the variance, the last is bias², and the middle vanishes because E[X − E[X]] = 0 while E[X] − μ is a constant."),
     ("Compute", "A step, noise σ = 0.5 per pixel, a box filter of n = 2h + 1 taps. Why does the MSE have a minimum, and where is it?",
      "The variance is σ² / n everywhere; the bias is non-zero only within h pixels of the step, and grows with h.",
      "Variance falls as 1 / n; the squared bias, averaged over the 60 pixels, grows roughly in proportion to h. Their sum is least at h = 6 — 13 taps — with bias² 0.0179 and variance 0.0192: MSE 0.0372, and 0.0372 ± 0.0001 simulated over 20,000 noisy steps. At the minimum the two are about equal — the usual shape of the trade."),
     ("Check", "Lesson 153's fp16 accumulator erred by 1.67 × 10⁻³. Is that within the bound?",
      "The bound is γ₁₆ × Σ|a_k b_k|; compare the error with the sum of the magnitudes of the products it came from.",
      "Yes. Recomputed on the same data in Python's float16, the largest error is 1.665 × 10⁻³ — the GPU's number — and the largest ratio of error to Σ|terms| is 1.7 × 10⁻³, under the bound's 7.87 × 10⁻³. Bounds are worst cases; real rounding errors partly cancel. fp32's bound, 9.5 × 10⁻⁷, likewise holds the portable path's 2.4 × 10⁻⁷."),
     ("Judgement", "Lesson 154's roulette check first used a tolerance of 0.2%. Using this day's Part four, what should it have been, and why?",
      "The two references' per-pixel difference had an rms of about 0.0007 at 512 paths, over 16,384 pixels.",
      "The difference of their means is uncertain by about 0.0007 / √16,384 = 5.5 × 10⁻⁶ — 0.003% of 0.1809 — so a tolerance near ten standard errors, 0.03%, is strict enough to see a real bias and loose enough never to fail by chance. 0.2% was seventy standard errors wide, and a −0.13% roulette bias fitted inside it.")]
write_maths_page(24, 'error-analysis', 'Error analysis', '&#128207;', 6, 4, S, (ROOT / 'tools/pages/M24.body.html').read_text(),
                 {'CHART': chart, 'QA': practice(Q), 'HARD': harder(H)})
