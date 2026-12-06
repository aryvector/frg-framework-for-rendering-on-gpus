"""Lesson 97, App A: how far the two lit halves of the reference app's picture are apart. Reads reference-a.png, the
capture appvariants.sh keeps of the reference app's run (a maintainer's file: your course has your own capture, in
Apps/97a/Output/RunApps/).   python3 halves.py > halves.out"""
from pathlib import Path
import numpy as np
from PIL import Image

picture = np.array(Image.open(Path(__file__).with_name('reference-a.png')).convert('RGB')).astype(int)
left, right = picture[:256, :256], picture[:256, 256:]
apart = np.abs(left - right).max(axis=2)
print('App A, the tray lit from the G-buffer (x 0 to 255) against lit from the ids (x 256 to 511), y 0 to 255:')
print(f'  pixels: {apart.size}; the same in every channel: {int((apart == 0).sum())}; 1 level apart: {int((apart == 1).sum())};'
      f' more: {int((apart > 1).sum())}')
print(f'  the largest difference in a channel: {int(apart.max())}')
