"""Title lighting geometry reconstructed from tomb4.exe 472ee0 / 472f50."""
import math
import struct


def static_gray(vertex_shade):
    """47131f: signed mesh shade becomes an eight-bit grayscale value."""
    signed = (vertex_shade & 0x7fff) - (vertex_shade & 0x8000)
    return (255 - (signed >> 5)) & 255


def static_prelight(placement_shade, vertex_shade):
    """47d900: static placement tint uses low bits for red, unlike rooms."""
    gray = static_gray(vertex_shade)
    return tuple((gray * (((placement_shade >> shift) & 31) * 8)) >> 8
                 for shift in (0, 5, 10))


def room_light(raw):
    """471b22..471da5: decode a non-fog room light to the original 86 bytes."""
    x, y, z, red, green, blue, kind, intensity, inner, outer, length, cutoff, dx, dy, dz = struct.unpack('<3i4Bh7f', raw)
    if kind not in (0, 1, 2, 3) or (kind == 2 and not (red or green or blue)):
        raise ValueError('Unsupported title room light')
    result = bytearray(86)
    scale = abs(intensity)*f32(1/8191)
    color = [f32(f32(c*f32(1/255))*scale) for c in (red, green, blue)]
    struct.pack_into('<6f', result, 0, x, y, z, *color)
    struct.pack_into('<i', result, 24, int(scale*255) if kind == 3 else 0)
    # acos receives invalid radius values for non-spot lights in the original;
    # those unused fields are retained as NaNs, rather than interpreted as cones.
    angle = lambda value: f32(2*math.acos(value)) if -1 <= value <= 1 else float('nan')
    theta, phi = angle(inner), angle(outer)
    if kind == 2 and phi > math.pi:
        phi = f32(math.pi)
    struct.pack_into('<8f', result, 28, inner, outer, theta, phi, cutoff, -dx, -dy, -dz)
    def ftol(value):
        # 4a02ec stores a signed 64-bit integer, returns its low 32 bits.
        integer = int(value) if math.isfinite(value) and -(1 << 63) <= value < (1 << 63) else -(1 << 63)
        return ((integer + (1 << 31)) & 0xffffffff) - (1 << 31)
    struct.pack_into('<6i', result, 60, x, y, z, *(ftol(v*-16384) for v in (dx, dy, dz)))
    result[84] = kind
    return bytes(result)


def f32(value):
    return struct.unpack('<f', struct.pack('<f', value))[0]


def normalize(vector):
    length = math.sqrt(sum(x*x for x in vector))
    return [f32(x/length) for x in vector] if length else list(vector)


def cross(a, b, c):
    ab = [b[i]-a[i] for i in range(3)]
    ac = [c[i]-a[i] for i in range(3)]
    return [f32(ab[2]*ac[1]-ab[1]*ac[2]),
            f32(ab[0]*ac[2]-ab[2]*ac[0]),
            f32(ab[1]*ac[0]-ab[0]*ac[1])]


def room_normals(geometry):
    vertices = geometry['vertices']
    normals = [[0.0]*3 for _ in vertices]
    for face in geometry['quads']+geometry['triangles']:
        ids = face[:-1]
        normal = cross(*(vertices[i] for i in ids[:3]))
        if len(ids) == 4:
            other = cross(*(vertices[ids[i]] for i in (0, 2, 3)))
            normal = [f32(a+b) for a, b in zip(normal, other)]
        normal = normalize(normal)
        for i in set(ids):
            normals[i] = [f32(a+b) for a, b in zip(normals[i], normal)]
    return [normalize(n) for n in normals]
