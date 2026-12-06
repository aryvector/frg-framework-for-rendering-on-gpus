#!/usr/bin/env python3
"""Writes math-weekends/M23-reservoir-sampling.html. Every number on it was computed by a script first — the combine bias exactly,
with fractions, and checked by simulation."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import D, ROOT, practice, harder, write_maths_page
Svg, Box, Arrow, Text = D['Svg'], D['Box'], D['Arrow'], D['Text']
pair = Svg('m23-pair', 660, 190,
    Box(20, 30, 200, 50, 'purple', 'pixel 1: sees light a only', 'target (1, 0): never keeps b', size=11),
    Box(430, 30, 210, 50, 'blue', 'pixel 2: needs a and b', 'target (1, 1): exact answer 2', size=11),
    Box(225, 110, 210, 50, 'yellow', 'combined: M = 2', 'but only 1 could have given b', size=11),
    Arrow(160, 80, 280, 107, 'MARKER'), Arrow(500, 80, 380, 107, 'MARKER'),
    Text(330, 182, 'dividing by M = 2 when only one reservoir could supply b: expected 3/2, not 2 — 25% too dark', 11, '#4A5568', 'middle'))
if D['TOO_WIDE']: raise SystemExit('\n'.join(D['TOO_WIDE']))
S = ['Part one · Keeping k of a stream, uniformly', 'Part two · Keeping one, by weight', 'Part three · Why RIS is unbiased',
     'Part four · When combining is biased, and the fix', 'Problems', 'Harder problems']
Q = [("In Algorithm R, keeping k items, with what probability does item i (counting from 1) enter the reservoir?", "k / i — and it then replaces a uniformly chosen one of the k."),
     ("Why does every item of a stream of n end up kept with probability k / n?", "Item i enters with k / i and then survives each later item j with 1 − 1/j = (j − 1) / j; the product telescopes to k / n. The same for every i."),
     ("Given the candidates, what is the expected value of RIS's f(y) × W?", "(1/M) × Σ f(x_i) / p(x_i) — exactly plain Monte Carlo's average over the same candidates. So RIS inherits plain Monte Carlo's unbiasedness."),
     ("What must hold between p̂ and f for RIS to stay unbiased?", "p̂ > 0 wherever f > 0. A candidate with f > 0 but p̂ = 0 counts in plain Monte Carlo's average but can never be kept.")]
H = [("Prove", "Show that weighted reservoir sampling of one item keeps item k with probability w_k / W_n, W being the running sum.",
      "Item k is kept on arrival with probability w_k / W_k, then survives item j with 1 − w_j / W_j = W_(j−1) / W_j.",
      "The survival factors telescope: W_k / W_(k+1) × … × W_(n−1) / W_n = W_k / W_n. Times w_k / W_k, that is w_k / W_n. Measured with weights 1, 1, 1, 1, 96: kept 0.0098, 0.0102, 0.0100, 0.0106 and 0.9593 of the time, against 0.01 and 0.96."),
     ("Prove", "Show that RIS is unbiased, given p̂ > 0 wherever f > 0.",
      "Condition on the M candidates. Candidate i is kept with probability w_i / Σw, where w_i = p̂(x_i) / p(x_i).",
      "E[f(y) W | candidates] = Σ_i (w_i / Σw) × f(x_i) × Σw / (M p̂(x_i)) = (1/M) Σ_i f(x_i) / p(x_i): plain Monte Carlo's average over the candidates, whose expected value is ∫ f. The Σw cancels — which is why p̂ never needs normalising — and the step dividing by p̂(x_i) needs p̂ > 0 wherever f > 0."),
     ("Compute", "Pixel 1 can only see light a — target (1, 0); pixel 2 sees both — target (1, 1), exact answer 2. Each draws one light uniformly; pixel 2 combines pixel 1's reservoir into its own, dividing by M = 2. What does pixel 2 average?",
      "Enumerate the four equally likely pairs of candidates. Pixel 1 keeps nothing when its candidate was b.",
      "3/2 — 25% too dark, computed exactly with fractions and 1.5013 by simulation. The count M = 2 includes pixel 1, which could never have supplied light b; so whenever b is the answer, it is divided by one reservoir too many."),
     ("Fix", "In the same example, divide instead by Z: the number of reservoirs whose target could have produced the kept light. What does pixel 2 average now?",
      "For light a, both pixels could have produced it: Z = 2. For light b, only pixel 2: Z = 1.",
      "Exactly 2 — unbiased. This is ReSTIR's unbiased combine. Its price is knowing, for each kept sample, which reservoirs could have produced it: their targets evaluated at the sample — and with visibility in the target, a shadow ray per reservoir. That is the cost Lesson 148's simple combine avoids, and the bias it accepts.")]
write_maths_page(23, 'reservoir-sampling', 'Reservoir sampling', '&#129699;', 6, 3, S, (ROOT / 'tools/pages/M23.body.html').read_text(),
                 {'PAIR': pair, 'QA': practice(Q), 'HARD': harder(H)})
