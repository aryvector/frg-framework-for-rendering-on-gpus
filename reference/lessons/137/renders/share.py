#!/usr/bin/env python3
"""App B's map worked out on the CPU, in doubles, by rows.comp's formulas: how much of the map's weight the sun's texels
hold (the share of the directions drawn from the map that go to the sun), the rows' prefix sum at a few rows, and the
chance that a cosine-weighted direction meets the sun's texels.  python3 share.py > share.out"""
import numpy as np

W, H = 256, 128
theta = np.pi * (np.arange(H) + 0.5) / H
phi = 2 * np.pi * (np.arange(W) + 0.5) / W
T, P = np.meshgrid(theta, phi, indexing='ij')
d = np.stack([np.sin(T) * np.cos(P), np.cos(T), np.sin(T) * np.sin(P)], -1)
ground, horizon, zenith = np.array([0.20, 0.17, 0.14]), np.array([1.00, 0.62, 0.35]), np.array([0.10, 0.20, 0.50])
t = np.sqrt(np.clip(d[..., 1], 0, None))[..., None]
light = np.where((d[..., 1] < 0)[..., None], ground, horizon * (1 - t) + zenith * t)
sun = np.array([-0.90, 0.20, 0.30]); sun /= np.linalg.norm(sun)
inside = (d @ sun) > 0.9962
light = light + inside[..., None] * np.array([100.0, 75.0, 45.0])
weight = (light @ np.array([0.2126, 0.7152, 0.0722])) * np.sin(T)
print(f'the sun: {inside.sum()} texels, {weight[inside].sum() / weight.sum():.3f} of the map\'s weight')
print(f'the ground: {weight[d[..., 1] < 0].sum() / weight.sum():.3f} of the map\'s weight')
cdf = np.cumsum(weight.sum(axis=1)) / weight.sum()
print('the rows\' prefix sum at rows 0, 25, 50 to 60, 63, 64, 96, 127: ' + ', '.join(f'{r} {cdf[r]:.3f}' for r in (0, 25, *range(50, 61), 63, 64, 96, 127)))
# The map holds the sun as whole texels: their solid angle, each (2 pi / 256) x (cos of its top edge - cos of its bottom).
edges = np.pi * np.arange(H + 1) / H
texel = (2 * np.pi / W) * (np.cos(edges[:-1]) - np.cos(edges[1:]))
solid = (inside * texel[:, None]).sum()
print(f'the sun\'s texels: {solid:.4f} of solid angle (its disc of 5 degrees: {2 * np.pi * (1 - 0.9962):.4f}); a '
      f'cosine-weighted direction meets them with a chance of at most {solid / np.pi:.4f}, 1 in {np.pi / solid:.0f}, '
      f'facing the sun')
