"""The finish of the pictures (0..1, screen values): dots in a small palette, as on an old screen."""
import numpy as np
from PIL import Image

F = np.float32
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], F) / 16 - .47


def palette(img, colours=64, dither=.045):
    """A small picture in a small palette with an ordered dither. The palette is chosen from the
    square root of how often each shade is there, so that a small bay or a delta keeps its own."""
    h, w = img.shape[:2]
    q = (np.clip(img, 0, 1) * 255).astype(np.uint8).reshape(-1, 3)
    code = (q >> 2).astype(np.int32) @ np.array([4096, 64, 1])
    kind, which, count = np.unique(code, return_inverse=True, return_counts=True)
    mean = np.stack([np.bincount(which.ravel(), q[:, c]) / count for c in range(3)], -1)
    pool = np.repeat(mean, np.ceil(count ** .5).astype(int), axis=0).astype(np.uint8)[None]
    d = np.tile(BAYER, (h // 4 + 1, w // 4 + 1))[:h, :w, None]
    a = Image.fromarray((np.clip(img + d * dither, 0, 1) * 255).astype(np.uint8))
    ref = Image.fromarray(pool).quantize(colours, Image.MEDIANCUT, kmeans=3)
    return np.asarray(a.quantize(palette=ref, dither=Image.NONE).convert('RGB'), F) / 255


def big(img):
    """Each dot 2 x 2, as the files have them."""
    return img.repeat(2, 0).repeat(2, 1)


def save(img, path):
    """Writes a picture of at most 256 colours with a palette, which halves the file."""
    a = (np.clip(img, 0, 1) * 255 + .5).astype(np.uint8)
    colours, index = np.unique(a.reshape(-1, 3), axis=0, return_inverse=True)
    im = Image.fromarray(index.reshape(a.shape[:2]).astype(np.uint8), 'P')
    im.putpalette(colours.tobytes())
    im.save(path, optimize=True)
