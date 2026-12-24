"""A small toolbox for making models in code: shapes, paint in the vertices, and a .glb writer."""

import json
import struct

import numpy as np
from scipy.spatial import ConvexHull


def srgb(color):
    """'#8a5a3c' or numbers from 0 to 1, to the linear numbers glTF wants."""
    if isinstance(color, str):
        color = [int(color[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return np.asarray(color, float) ** 2.2


class Mesh:
    """Triangles with a colour and an amount of sway for every corner."""

    def __init__(self, vertices, faces, color="#ffffff", sway=0.0):
        self.v = np.asarray(vertices, float).reshape(-1, 3)
        self.f = np.asarray(faces, int).reshape(-1, 3)
        color = np.asarray(color) if not isinstance(color, str) else srgb(color)
        self.c = np.broadcast_to(color, (len(self.v), 3)).copy()
        self.s = np.broadcast_to(np.asarray(sway, float), (len(self.v),)).copy()
        self.n = np.full((len(self.v), 3), np.nan)  # own normals, where the shape should not decide

    def copy(self):
        mesh = Mesh(self.v.copy(), self.f.copy(), self.c.copy(), self.s.copy())
        mesh.n = self.n.copy()
        return mesh

    def move(self, x=0.0, y=0.0, z=0.0):
        self.v += [x, y, z]
        return self

    def scale(self, x, y=None, z=None):
        factor = np.array([x, x if y is None else y, x if z is None else z], float)
        self.v *= factor
        if np.prod(factor) < 0:
            self.f = self.f[:, ::-1]
        return self

    def turn(self, axis, degrees):
        a = np.radians(degrees)
        i, j = {"x": (1, 2), "y": (2, 0), "z": (0, 1)}[axis]
        m = np.eye(3)
        m[i, i] = m[j, j] = np.cos(a)
        m[j, i], m[i, j] = np.sin(a), -np.sin(a)
        self.v = self.v @ m.T
        return self

    def tint(self, amount, random):
        """Every connected piece gets a slightly different shade."""
        self.c *= 1 + random.uniform(-amount, amount)
        return self

    def shade(self, low, high, axis=1):
        """Darker at the bottom, as if less light got there."""
        t = (self.v[:, axis] - self.v[:, axis].min()) / max(np.ptp(self.v[:, axis]), 1e-6)
        self.c *= (low + (high - low) * t)[:, None]
        return self


def join(*meshes):
    meshes = [m for item in meshes for m in (item if isinstance(item, (list, tuple)) else [item])]
    result = Mesh(np.zeros((0, 3)), np.zeros((0, 3), int))
    offset = np.cumsum([0] + [len(m.v) for m in meshes])
    result.v = np.concatenate([m.v for m in meshes])
    result.f = np.concatenate([m.f + o for m, o in zip(meshes, offset)])
    result.c = np.concatenate([m.c for m in meshes])
    result.s = np.concatenate([m.s for m in meshes])
    result.n = np.concatenate([m.n for m in meshes])
    return result


def hull(points, color):
    points = np.asarray(points, float)
    shape = ConvexHull(points)
    faces = shape.simplices.copy()
    middle = points[shape.vertices].mean(0)
    a, b, c = (points[faces[:, i]] for i in range(3))
    inside = np.einsum("ij,ij->i", np.cross(b - a, c - a), a - middle) < 0
    faces[inside] = faces[inside][:, ::-1]
    used, faces = np.unique(faces, return_inverse=True)
    return Mesh(points[used], faces.reshape(-1, 3), color)


def block(x, y, z, color, bevel=0.02):
    """A box around the origin with cut edges, which catch the light."""
    half = np.array([x, y, z]) / 2
    bevel = min(bevel, half.min() * 0.6)
    points = []
    for signs in np.ndindex(2, 2, 2):
        sign = np.array(signs) * 2 - 1
        for axis in range(3):
            corner = half - bevel
            corner[axis] = half[axis]
            points.append(corner * sign)
    return hull(points, color)


def beam(start, end, width, color, height=None, bevel=0.012):
    """A board from one point to another."""
    start, end = np.asarray(start, float), np.asarray(end, float)
    along = end - start
    length = np.linalg.norm(along)
    along /= length
    side = np.cross([0, 1, 0] if abs(along[1]) < 0.95 else [1, 0, 0], along)
    side /= np.linalg.norm(side)
    mesh = block(width, height or width, length, color, bevel)
    mesh.v = mesh.v @ np.array([side, np.cross(along, side), along]) + (start + end) / 2
    return mesh


def turned(profile, color, segments=20):
    """Spins a list of (radius, height) around the Y axis, from the bottom to the top."""
    profile = np.asarray(profile, float)
    angles = np.arange(segments) * 2 * np.pi / segments
    rings = [np.column_stack([np.sin(angles) * r, np.full(segments, h), np.cos(angles) * r]) for r, h in profile]
    faces = []
    for ring in range(len(profile) - 1):
        for i in range(segments):
            j = (i + 1) % segments
            a, b, c, d = ring * segments + i, ring * segments + j, (ring + 1) * segments + i, (ring + 1) * segments + j
            faces += [[a, b, d], [a, d, c]]
    mesh = Mesh(np.concatenate(rings), faces, color)
    return clean(mesh)


def tube(points, radius, color, segments=8):
    """A pipe or a rope through the points."""
    points = np.asarray(points, float)
    radius = np.broadcast_to(radius, len(points))
    rings = []
    for i, p in enumerate(points):
        along = points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]
        along /= np.linalg.norm(along)
        side = np.cross(along, [0, 1, 0] if abs(along[1]) < 0.9 else [1, 0, 0])
        side /= np.linalg.norm(side)
        up = np.cross(side, along)
        angles = np.arange(segments) * 2 * np.pi / segments
        rings.append(p + (np.cos(angles)[:, None] * side + np.sin(angles)[:, None] * up) * radius[i])
    faces = []
    n = segments
    for ring in range(len(points) - 1):
        for i in range(n):
            j = (i + 1) % n
            a, b, c, d = ring * n + i, ring * n + j, (ring + 1) * n + i, (ring + 1) * n + j
            faces += [[a, d, b], [a, c, d]]
    last = (len(points) - 1) * n
    faces += [[0, i, i + 1] for i in range(1, n - 1)] + [[last, last + i + 1, last + i] for i in range(1, n - 1)]
    return Mesh(np.concatenate(rings), faces, color)


def ball(radius, color, detail=2):
    t = (1 + 5 ** 0.5) / 2
    points = np.array([[-1, t, 0], [1, t, 0], [-1, -t, 0], [1, -t, 0], [0, -1, t], [0, 1, t],
                       [0, -1, -t], [0, 1, -t], [t, 0, -1], [t, 0, 1], [-t, 0, -1], [-t, 0, 1]])
    points /= np.linalg.norm(points[0])
    for _ in range(detail):
        faces = ConvexHull(points).simplices
        edges = np.concatenate([faces[:, [0, 1]], faces[:, [1, 2]], faces[:, [2, 0]]])
        middle = points[edges[:, 0]] + points[edges[:, 1]]
        middle /= np.linalg.norm(middle, axis=1)[:, None]
        points = np.unique(np.round(np.concatenate([points, middle]), 7), axis=0)
    return hull(points * radius, color)


def clean(mesh):
    """Removes triangles without an area."""
    a, b, c = (mesh.v[mesh.f[:, i]] for i in range(3))
    mesh.f = mesh.f[np.linalg.norm(np.cross(b - a, c - a), axis=1) > 1e-10]
    return mesh


def corners(mesh, smooth):
    """Splits the mesh so that edges sharper than `smooth` degrees stay sharp."""
    mesh = clean(mesh)
    a, b, c = (mesh.v[mesh.f[:, i]] for i in range(3))
    area = np.cross(b - a, c - a)
    flat = area / np.linalg.norm(area, axis=1)[:, None]
    # Points at the same place belong together even if they are stored twice.
    _, place = np.unique(np.round(mesh.v, 5), axis=0, return_inverse=True)
    place = place.reshape(-1)
    around = {}
    for face, corner in enumerate(mesh.f):
        for vertex in corner:
            around.setdefault(place[vertex], []).append(face)
    limit = np.cos(np.radians(smooth))
    around = {k: np.array(list(set(v))) for k, v in around.items()}
    index = mesh.f.reshape(-1)
    normals = np.empty((len(index), 3))
    given = np.isfinite(mesh.n[:, 0])
    for i, vertex in enumerate(index):
        if given[vertex]:
            normals[i] = mesh.n[vertex] / np.linalg.norm(mesh.n[vertex])
            continue
        own = flat[i // 3]
        near = around[place[vertex]]
        near = near[flat[near] @ own > limit]
        normal = area[near].sum(0)
        normals[i] = normal / np.linalg.norm(normal)
    data = np.column_stack([mesh.v[index], normals, mesh.c[index], mesh.s[index]]).astype(np.float32)
    data, faces = np.unique(np.round(data, 5), axis=0, return_inverse=True)
    return data, faces.reshape(-1).astype(np.uint32)


class Model:
    """Collects meshes that share a material and writes them to a .glb file."""

    def __init__(self):
        self.parts = []

    def add(self, mesh, roughness=0.85, metallic=0.0, emission=None, smooth=35):
        mesh = join(mesh) if isinstance(mesh, (list, tuple)) else mesh
        self.parts.append((mesh, roughness, metallic, emission, smooth))
        return self

    def save(self, path):
        gltf = {"asset": {"version": "2.0", "generator": "engine3d tools"}, "scene": 0, "scenes": [{"nodes": [0]}],
                "nodes": [{"mesh": 0}], "meshes": [{"primitives": []}], "materials": [], "accessors": [],
                "bufferViews": [], "buffers": []}
        blob = bytearray()

        def store(array, kind, component, target):
            data = array.tobytes()
            gltf["bufferViews"].append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data), "target": target})
            accessor = {"bufferView": len(gltf["bufferViews"]) - 1, "componentType": component,
                        "count": len(array), "type": kind}
            if kind == "VEC3":
                accessor["min"], accessor["max"] = array.min(0).tolist(), array.max(0).tolist()
            gltf["accessors"].append(accessor)
            blob.extend(data)
            blob.extend(b"\0" * (-len(blob) % 4))
            return len(gltf["accessors"]) - 1

        for mesh, roughness, metallic, emission, smooth in self.parts:
            data, faces = corners(mesh, smooth)
            attributes = {"POSITION": store(data[:, 0:3], "VEC3", 5126, 34962),
                          "NORMAL": store(data[:, 3:6], "VEC3", 5126, 34962),
                          "COLOR_0": store(data[:, 6:9], "VEC3", 5126, 34962)}
            if data[:, 9].any():
                attributes["_SWAY"] = store(data[:, 9], "SCALAR", 5126, 34962)
            material = {"pbrMetallicRoughness": {"roughnessFactor": roughness, "metallicFactor": metallic}}
            if emission is not None:
                strength = max(1.0, float(np.max(emission)))
                material["emissiveFactor"] = (np.asarray(emission, float) / strength).tolist()
                if strength > 1:
                    material["extensions"] = {"KHR_materials_emissive_strength": {"emissiveStrength": strength}}
                    gltf["extensionsUsed"] = ["KHR_materials_emissive_strength"]
            gltf["materials"].append(material)
            gltf["meshes"][0]["primitives"].append(
                {"attributes": attributes, "indices": store(faces, "SCALAR", 5125, 34963),
                 "material": len(gltf["materials"]) - 1})
        gltf["buffers"] = [{"byteLength": len(blob)}]
        text = json.dumps(gltf, separators=(",", ":")).encode()
        text += b" " * (-len(text) % 4)
        with open(path, "wb") as file:
            file.write(struct.pack("<4sII", b"glTF", 2, 28 + len(text) + len(blob)))
            file.write(struct.pack("<I4s", len(text), b"JSON") + text)
            file.write(struct.pack("<I4s", len(blob), b"BIN\0") + blob)


def save_shapes(path, boxes, body=None):
    """Collision boxes for a model, each a pair of middle and size. `body` is the box that floats
    and decides how heavy the model is to turn; nothing collides with it."""
    data = [{"offset": np.round(m, 3).tolist(), "size": np.round(s, 3).tolist()} for m, s in boxes]
    if body:
        data.insert(0, {"body": True, "offset": np.round(body[0], 3).tolist(), "size": np.round(body[1], 3).tolist()})
    with open(path, "w") as file:
        json.dump(data, file, indent=0)
        file.write("\n")


def noise(x, y, seed=0):
    """Smooth noise from -1 to 1 at any place."""
    def corner(ix, iy):
        n = (ix * 374761393 + iy * 668265263 + seed * 1442695041) & 0xFFFFFFFF
        n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
        return ((n ^ (n >> 16)) & 0xFFFF) / 32767.5 - 1

    x, y = np.asarray(x, float), np.asarray(y, float)
    ix, iy = np.floor(x).astype(np.int64), np.floor(y).astype(np.int64)
    fx, fy = x - ix, y - iy
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    top = corner(ix, iy) * (1 - fx) + corner(ix + 1, iy) * fx
    low = corner(ix, iy + 1) * (1 - fx) + corner(ix + 1, iy + 1) * fx
    return top * (1 - fy) + low * fy


def layered(x, y, seed=0, layers=4):
    return sum(noise(x * 2 ** i, y * 2 ** i, seed + i * 17) * 0.5 ** i for i in range(layers)) / (2 - 0.5 ** (layers - 1))
