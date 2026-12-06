"""Lesson 46, Step 10's answers and the wrong answers each tolerance excludes. python3 questions.py > questions.out"""
import numpy as np
def enc(l): l = np.asarray(l, float); return np.where(l <= 0.0031308, 12.92 * l, 1.055 * np.power(l, 1 / 2.4) - 0.055)
def dec(e): e = np.asarray(e, float); return np.where(e <= 0.04045, e / 12.92, np.power((e + 0.055) / 1.055, 2.4))
print('Q1 enc(0.2) x 255', float(enc(0.2)) * 255, 'shortcut', 0.2 ** (1 / 2.2) * 255, 'no scale and offset', 0.2 ** (1 / 2.4) * 255, 'unencoded', 0.2 * 255)
print('Q2 dec(0.55)', float(dec(0.55)), 'shortcut', 0.55 ** 2.2, '; dec(0.2)', float(dec(0.2)), 'its share as a number', 0.2 / float(dec(0.2)))
cols = [c for c in range(512) if (c + 0.5) / 512 <= 0.0031308]
print('Q3 columns on the line', len(cols), cols, ' with the decoding edge', len([c for c in range(512) if (c + 0.5) / 512 <= 0.04045]))
l0 = 0.5 / 512; l1 = 1.5 / 512
print('   column 0: line', 12.92 * l0 * 255, 'power', (1.055 * l0 ** (1 / 2.4) - 0.055) * 255, '; column 1: line', 12.92 * l1 * 255, 'power', (1.055 * l1 ** (1 / 2.4) - 0.055) * 255)
print('Q4 blue at x 0.25', float(enc(0.25 * dec(0.2))) * 255, 'no decode', float(enc(0.25 * 0.2)) * 255, 'numbers', 0.25 * 0.2 * 255,
      'light not encoded', float(dec(0.2)) * 0.25 * 255, 'the middle', float(enc(0.5 * dec(0.2))) * 255, 'at pixel 128', float(enc((128.5 / 512) * dec(0.2))) * 255)
print('Q5 encoded twice', float(enc(enc(0.5))) * 255, 'once', float(enc(0.5)) * 255)
