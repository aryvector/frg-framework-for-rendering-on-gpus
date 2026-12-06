"""Lesson 96: for every pixel of the 256 x 192 frame that shows the floor, the two rates of change of the texture
coordinate, in texels a pixel, worked out from the camera of measure96.cpp's Project (a ray through the pixel's centre to the
floor y = 0) and the tiles of tiles.bin (in this folder): the sixteen of 0.6 wide and 0.7 deep, and the narrow seventeenth, 0.03 wide
(x -0.015 to 0.015) and 0.4 deep (z 0.45 to 0.85); coordinates 0 to 1 each; both rates from the pixel's own tile, as the
resolve takes them. Counts the sixteen tiles' pixels, and those whose horizontal rate is the larger; then the narrow
tile's, with the level each asks for, log2 of the larger rate, and the level with the vertical rate alone; then, over
the narrow tile's pixels, the horizontal rate over the vertical, and the pixels of a row its coordinate takes from 0 to 1.
    python3 rates.py > rates.out"""
import math
S, C = 0.4327, 0.9015          # measure96.cpp's Project: sin and cos of the camera's pitch
W, H = 256, 192


def floor_at(px, py):
    """The floor point a pixel position shows, or None for the sky."""
    nx, ny = px / W * 2.0 - 1.0, py / H * 2.0 - 1.0
    y, z = -ny, 1.0                        # the view ray in the camera's (x, y, z), as Project's inverse
    vy, vz = C * y - S * z, S * y + C * z  # rotated back by the pitch
    if vy >= 0.0:
        return None
    t = -1.2 / vy                          # the camera is 1.2 above the floor
    return t * nx, t * vz


def uv(x, z, tile):
    i, j = tile
    return (x - (-1.2 + 0.6 * i)) / 0.6, (z - (0.9 + 0.7 * j)) / 0.7


floor = larger = 0
ratio = 0.0
for Y in range(H):
    for X in range(W):
        p = floor_at(X + 0.5, Y + 0.5)
        if p is None or not (-1.2 <= p[0] < 1.2 and 0.9 <= p[1] < 3.7):
            continue
        tile = (int((p[0] + 1.2) // 0.6), int((p[1] - 0.9) // 0.7))
        here = uv(*p, tile)
        right, down = uv(*floor_at(X + 1.5, Y + 0.5), tile), uv(*floor_at(X + 0.5, Y + 1.5), tile)
        rx = math.hypot(right[0] - here[0], right[1] - here[1]) * 64.0
        ry = math.hypot(down[0] - here[0], down[1] - here[1]) * 64.0
        floor += 1
        larger += rx > ry
        ratio = max(ratio, rx / ry)
print(f'the sixteen tiles: {floor} pixels; the horizontal rate the larger: {larger}')
print(f'the largest horizontal rate over the vertical: {ratio:.3f}')

# the narrow tile
def thin_uv(x, z):
    return (x + 0.015) / 0.03, (z - 0.45) / 0.4
levels, vertical, ratios, spans, n = [], [], [], [], 0
for Y in range(H):
    for X in range(W):
        p = floor_at(X + 0.5, Y + 0.5)
        if p is None or not (-0.015 <= p[0] < 0.015 and 0.45 <= p[1] < 0.85):
            continue
        here = thin_uv(*p)
        right, down = thin_uv(*floor_at(X + 1.5, Y + 0.5)), thin_uv(*floor_at(X + 0.5, Y + 1.5))
        rx = math.hypot(right[0] - here[0], right[1] - here[1]) * 64.0
        ry = math.hypot(down[0] - here[0], down[1] - here[1]) * 64.0
        n += 1
        levels.append(math.log2(max(rx, ry)))
        vertical.append(math.log2(ry))
        ratios.append(rx / ry)
        spans.append(1.0 / abs(right[0] - here[0]))      # pixels along a row to cross the coordinate's 0 to 1
        if (X, Y) == (127, 158):
            at = (math.log2(max(rx, ry)), math.log2(ry), rx / ry)
print(f'the narrow tile: {n} pixels; the level they ask for {min(levels):.2f} to {max(levels):.2f}, '
      f'with the vertical rate alone {min(vertical):.2f} to {max(vertical):.2f}')
print(f'the narrow tile: the horizontal rate {min(ratios):.1f} to {max(ratios):.1f} times the vertical; '
      f'its width of coordinates, 0 to 1, crossed in {min(spans):.1f} to {max(spans):.1f} pixels of a row')
print(f'at (127, 158): level {at[0]:.2f}, with the vertical rate alone {at[1]:.2f}; the horizontal rate {at[2]:.1f} times the vertical')
