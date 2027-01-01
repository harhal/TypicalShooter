"""Source art of the materialization circle (Docs/Features/Materialization.md): the sign's texture and the meshes its materials are
drawn on. Plain Python, no packages: python make_materialization.py -> files beside it. Import them by hand or with a script."""

import math
import os
import random
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
SIZE = 160


def polar(radius, angle):
    return radius * math.cos(angle), radius * math.sin(angle)


def corner(i):
    return math.radians(90 + 60 * i)


class Sign:
    """Hard pixels: a pixel is on when its centre is inside a stroke."""

    def __init__(self):
        self.on = [[False] * SIZE for _ in range(SIZE)]

    def paint(self, inside, value=True):
        for row in range(SIZE):
            for col in range(SIZE):
                if inside(col + 0.5 - SIZE / 2, SIZE / 2 - row - 0.5):
                    self.on[row][col] = value

    def circle(self, radius, width, centre=(0, 0)):
        self.paint(lambda x, y: abs(math.hypot(x - centre[0], y - centre[1]) - radius) <= width / 2)

    def disc(self, radius, centre=(0, 0), value=True):
        self.paint(lambda x, y: math.hypot(x - centre[0], y - centre[1]) <= radius, value)

    def line(self, a, b, width):
        dx, dy = b[0] - a[0], b[1] - a[1]
        length = dx * dx + dy * dy

        def inside(x, y):
            t = max(0.0, min(1.0, ((x - a[0]) * dx + (y - a[1]) * dy) / length))
            return math.hypot(x - a[0] - t * dx, y - a[1] - t * dy) <= width / 2

        self.paint(inside)

    def polygon(self, points, width):
        for a, b in zip(points, points[1:] + points[:1]):
            self.line(a, b, width)

    def hexagon(self, radius, width, turn=0.0):
        self.polygon([polar(radius, corner(i) + turn) for i in range(6)], width)

    def rune(self, angle, dice):
        """A stroke along the radius with one or two short ones at its side."""
        self.line(polar(65.5, angle), polar(73.5, angle), 1.5)
        for _ in range(dice.randint(1, 2)):
            at = dice.uniform(66.5, 72.5)
            side = dice.choice((-1, 1)) * 3.5 / at
            self.line(polar(at, angle), polar(at + dice.uniform(-2, 2), angle + side), 1.5)

    def save(self, path):
        rows = b"".join(b"\0" + bytes(255 if on else 0 for on in row) for row in self.on)

        def chunk(kind, data):
            return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

        with open(path, "wb") as file:
            file.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 0, 0, 0, 0))
                       + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def draw_sign():
    sign = Sign()
    dice = random.Random(7)
    sign.circle(77, 3)
    sign.circle(62, 2)
    for slot in range(30):
        if slot % 5:
            sign.rune(math.radians(90 + 12 * slot), dice)
    sign.hexagon(62, 3)
    sign.hexagon(53.7, 2, math.radians(30))
    sign.hexagon(46, 2)
    for i in range(6):
        sign.line(polar(25, corner(i)), polar(46, corner(i)), 3)
        sign.line(polar(36, corner(i) - 0.16), polar(36, corner(i) + 0.16), 2)
    sign.disc(24, value=False)
    sign.hexagon(25, 3)
    sign.polygon([(-16, 0), (0, -10), (16, 0), (0, 10)], 2)
    sign.line((0, -7), (0, 7), 3)
    for i in range(6):
        centre = polar(69.5, corner(i))
        sign.disc(6, centre, False)
        sign.circle(5, 2, centre)
        sign.disc(1.5, centre)
    sign.save(os.path.join(HERE, "T_MaterializationSign.png"))


def write_obj(name, vertices, uvs, faces):
    with open(os.path.join(HERE, name + ".obj"), "w", newline="\n") as file:
        file.write("o %s\n" % name)
        file.writelines("v %.4f %.4f %.4f\n" % v for v in vertices)
        file.writelines("vt %.6f %.6f\n" % uv for uv in uvs)
        file.writelines("f " + " ".join("%d/%d" % (i + 1, i + 1) for i in face) + "\n" for face in faces)


def make_tube(name, sides):
    """An open prism of radius 50 and height 100 on its floor."""
    vertices, uvs, faces = [], [], []
    for i in range(sides + 1):
        x, y = polar(50, 2 * math.pi * i / sides)
        for z in (0, 100):
            vertices.append((x, y, z))
            uvs.append((i / sides, z / 100))
    for i in range(sides):
        a = 2 * i
        faces += [(a, a + 2, a + 3), (a, a + 3, a + 1)]
    write_obj(name, vertices, uvs, faces)


def make_sparks(name, count, size):
    """Cubes that all lie in the origin: U says which one it is, the material throws them about."""
    vertices, uvs, faces = [], [], []
    half = size / 2
    for cube in range(count):
        for axis in range(3):
            for sign in (-1, 1):
                first = len(vertices)
                for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    point = [0.0, 0.0, 0.0]
                    point[axis] = sign * half
                    point[(axis + 1) % 3] = a * half * sign
                    point[(axis + 2) % 3] = b * half
                    vertices.append(tuple(point))
                    uvs.append(((cube + 0.5) / count, 0.5))
                faces += [(first, first + 1, first + 2), (first, first + 2, first + 3)]
    write_obj(name, vertices, uvs, faces)


if __name__ == "__main__":
    draw_sign()
    make_tube("SM_MaterializationTrail", 48)
    make_tube("SM_MaterializationBarrier", 6)
    make_sparks("SM_MaterializationSparks", 46, 2.4)
    # Five shots at once, a dozen pieces each.
    make_sparks("SM_MaterializationShards", 60, 2.6)
