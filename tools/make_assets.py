"""Makes the models and textures in assets/. They are committed, so this is only needed to change them.

    pip install trimesh scipy pillow numpy
    python tools/make_assets.py
"""

from pathlib import Path

import numpy as np
import trimesh
from PIL import Image
from scipy.ndimage import gaussian_filter
from trimesh.creation import box, cone, cylinder, icosphere
from trimesh.transformations import rotation_matrix, translation_matrix
from trimesh.visual.material import PBRMaterial

ASSETS = Path(__file__).resolve().parent.parent / "assets"
random = np.random.default_rng(7)


def material(color, roughness=0.8, metallic=0.0, emission=None):
    return PBRMaterial(
        baseColorFactor=[*color, 1.0],
        roughnessFactor=roughness,
        metallicFactor=metallic,
        emissiveFactor=emission,
    )


def paint(mesh, look, smooth_angle=35):
    """Smooth shading, but with sharp edges where faces meet at a larger angle."""
    mesh = trimesh.graph.smooth_shade(mesh, angle=np.radians(smooth_angle))
    normals = mesh.vertex_normals.copy()
    mesh = trimesh.Trimesh(mesh.vertices, mesh.faces, vertex_normals=normals, process=False)
    mesh.visual = trimesh.visual.TextureVisuals(uv=np.zeros((len(mesh.vertices), 2)), material=look)
    return mesh


def upright(mesh):
    """trimesh builds along Z, the engine has Y up."""
    mesh.apply_transform(rotation_matrix(-np.pi / 2, [1, 0, 0]))
    return mesh


def at(mesh, x=0.0, y=0.0, z=0.0):
    mesh.apply_transform(translation_matrix([x, y, z]))
    return mesh


def beveled_box(size, bevel):
    size = np.asarray(size, float) / 2
    corners = []
    for signs in np.ndindex(2, 2, 2):
        sign = np.array(signs) * 2 - 1
        for axis in range(3):
            corner = size - bevel
            corner[axis] = size[axis]
            corners.append(corner * sign)
    return trimesh.convex.convex_hull(np.array(corners))


def lathe(profile, sections=40):
    return upright(trimesh.creation.revolve(np.array(profile), sections=sections))


def save(name, parts):
    scene = trimesh.Scene()
    for index, part in enumerate(parts):
        scene.add_geometry(part, node_name=f"part{index}", geom_name=f"part{index}")
    data = scene.export(file_type="glb", include_normals=True)
    (ASSETS / "models" / name).write_bytes(data)


def crate():
    light = material([0.62, 0.40, 0.20], 0.75)
    dark = material([0.40, 0.235, 0.105], 0.7)
    parts = []
    for axis in range(3):
        turn = rotation_matrix(np.pi / 2, [[0, 0, 1], [0, 1, 0], [1, 0, 0]][axis])
        for side in (-1, 1):
            for plank in range(4):
                board = beveled_box([0.205, 0.05, 0.9], 0.008)
                at(board, (plank - 1.5) * 0.212, side * 0.445)
                if axis != 1:
                    board.apply_transform(turn)
                    parts.append(paint(board, light, 20))
    for side in (-1, 1):
        for plank in range(4):
            parts.append(paint(at(beveled_box([0.205, 0.05, 0.9], 0.008), (plank - 1.5) * 0.212, side * 0.445), light, 20))
    for a in (-1, 1):
        for b in (-1, 1):
            parts.append(paint(at(beveled_box([0.12, 1.0, 0.12], 0.012), a * 0.44, 0, b * 0.44), dark, 20))
            parts.append(paint(at(beveled_box([0.77, 0.12, 0.12], 0.012), 0, a * 0.44, b * 0.44), dark, 20))
            parts.append(paint(at(beveled_box([0.12, 0.12, 0.77], 0.012), a * 0.44, b * 0.44, 0), dark, 20))
    save("crate.glb", merge(parts, [light, dark]))


def merge(parts, looks):
    """One mesh for each material instead of one for each board."""
    merged = []
    for look in looks:
        same = [p for p in parts if p.visual.material is look]
        vertices, faces, normals, offset = [], [], [], 0
        for part in same:
            vertices.append(part.vertices)
            normals.append(part.vertex_normals)
            faces.append(part.faces + offset)
            offset += len(part.vertices)
        mesh = trimesh.Trimesh(np.concatenate(vertices), np.concatenate(faces),
                               vertex_normals=np.concatenate(normals), process=False)
        mesh.visual = trimesh.visual.TextureVisuals(uv=np.zeros((offset, 2)), material=look)
        merged.append(mesh)
    return merged


def coin():
    gold = material([1.0, 0.63, 0.16], 0.28, 1.0)
    rim = [[0, -0.03], [0.26, -0.03], [0.28, -0.05], [0.33, -0.05], [0.35, -0.035],
           [0.35, 0.035], [0.33, 0.05], [0.28, 0.05], [0.26, 0.03], [0, 0.03]]
    body = trimesh.creation.revolve(np.array(rim), sections=48)
    star = trimesh.creation.extrude_polygon(star_shape(0.17, 0.075), 0.085)
    at(star, 0, 0, -0.0425)
    save("coin.glb", merge([paint(body, gold), paint(star, gold)], [gold]))


def star_shape(outer, inner):
    from shapely.geometry import Polygon

    angles = np.pi / 2 + np.arange(10) * np.pi / 5
    radius = np.where(np.arange(10) % 2 == 0, outer, inner)
    return Polygon(np.column_stack([np.cos(angles) * radius, np.sin(angles) * radius]))


def flag():
    metal = material([0.75, 0.76, 0.78], 0.35, 0.9)
    cloth = material([0.80, 0.07, 0.06], 0.85)
    pole = at(upright(cylinder(0.045, 3.0, sections=20)), 0, 1.5)
    top = at(icosphere(3, 0.09), 0, 3.05)
    base = lathe([[0, 0], [0.32, 0], [0.32, 0.06], [0.12, 0.12], [0, 0.12]])

    columns, rows = 24, 8
    u, v = np.meshgrid(np.linspace(0, 1, columns), np.linspace(0, 1, rows))
    wave = np.sin(u * 7.0 + v * 0.8) * 0.11 * u
    front = np.column_stack([(0.04 + u * 1.35).ravel(), (2.9 - v * 0.85 - u * 0.08).ravel(), wave.ravel()])
    quad = np.array([[r * columns + c, (r + 1) * columns + c, r * columns + c + 1, (r + 1) * columns + c + 1]
                     for r in range(rows - 1) for c in range(columns - 1)])
    faces = np.concatenate([quad[:, [0, 1, 2]], quad[:, [2, 1, 3]]])
    sides = []
    for flip in (1, -1):
        mesh = trimesh.Trimesh(front + [0, 0, 0.006 * flip], faces[:, ::flip], process=False)
        sides.append(paint(mesh, cloth, 80))
    save("flag.glb", merge([paint(pole, metal), paint(top, metal, 80), paint(base, metal), *sides], [metal, cloth]))


def tree():
    bark = material([0.23, 0.13, 0.07], 0.95)
    leaves = material([0.055, 0.17, 0.045], 0.9)
    trunk = lathe([[0, 0], [0.2, 0], [0.13, 0.35], [0.1, 1.1], [0, 1.1]], 14)
    parts = [paint(trunk, bark, 60)]
    for level, (radius, height, bottom) in enumerate([(1.05, 1.3, 0.75), (0.85, 1.15, 1.45), (0.6, 1.05, 2.1)]):
        points = 11
        angles = np.arange(points * 2) * np.pi / points + level * 0.4
        rim = np.where(np.arange(points * 2) % 2 == 0, radius, radius * 0.78) * random.uniform(0.94, 1.06, points * 2)
        drop = np.where(np.arange(points * 2) % 2 == 0, -0.1, 0.06)
        ring = np.column_stack([np.cos(angles) * rim, bottom + drop, np.sin(angles) * rim])
        vertices = np.vstack([ring, [[0, bottom + height, 0], [0, bottom + 0.2, 0]]])
        faces = []
        for i in range(points * 2):
            j = (i + 1) % (points * 2)
            faces += [[j, i, points * 2], [i, j, points * 2 + 1]]
        parts.append(paint(trimesh.Trimesh(vertices, faces, process=False), leaves, 12))
    save("tree.glb", merge(parts, [bark, leaves]))


def rock():
    stone = material([0.36, 0.35, 0.34], 0.95)
    points = icosphere(2, 0.5).vertices
    points = points * random.uniform(0.82, 1.05, (len(points), 1)) * [1.15, 0.75, 0.95]
    points[:, 1] = np.maximum(points[:, 1], -0.22)
    mesh = trimesh.convex.convex_hull(points)
    at(mesh, 0, 0.22)
    save("rock.glb", [paint(mesh, stone, 8)])


def lamp():
    iron = material([0.06, 0.065, 0.07], 0.45, 0.6)
    glow = material([1.0, 0.85, 0.6], 0.4, 0.0, [1.0, 0.62, 0.25])
    glow.emissiveFactor = [1.0, 0.62, 0.25]
    post = lathe([[0, 0], [0.2, 0], [0.2, 0.08], [0.09, 0.2], [0.05, 0.4], [0.045, 2.2], [0.12, 2.3], [0, 2.3]], 24)
    cap = at(lathe([[0, 0], [0.24, 0], [0.05, 0.16], [0, 0.16]], 24), 0, 2.62)
    globe = at(icosphere(3, 0.17), 0, 2.46)
    save("lamp.glb", merge([paint(post, iron), paint(cap, iron), paint(globe, glow, 80)], [iron, glow]))


def noise(size, scales, seed):
    """Soft noise that repeats without a seam, from 0 to 1."""
    source = np.random.default_rng(seed)
    total = np.zeros((size, size))
    for scale, weight in scales:
        layer = gaussian_filter(source.standard_normal((size, size)), scale, mode="wrap")
        total += layer / layer.std() * weight
    total -= total.min()
    return total / total.max()


def blend(low, high, amount):
    return np.asarray(low) + (np.asarray(high) - np.asarray(low)) * amount[..., None]


def save_texture(name, picture):
    Image.fromarray(np.clip(picture * 255, 0, 255).astype(np.uint8)).save(ASSETS / "textures" / name)


def save_bumps(name, height, strength):
    """A normal map: which way the surface faces where the height changes."""
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * strength
    normal = np.dstack([-dx, dy, np.ones_like(height)])
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    save_texture(name + "_normal.jpg", normal * 0.5 + 0.5)


def textures():
    size = 512
    y, x = np.mgrid[0:size, 0:size] / size

    grass = noise(size, [(1.2, 1), (5, 0.8), (40, 1.0)], 1)
    save_texture("grass.jpg", blend([0.16, 0.27, 0.09], [0.45, 0.58, 0.24], grass))
    save_bumps("grass", grass, 3)

    grain = noise(size, [(1.0, 1), (6, 0.8)], 2)
    tiles = blend([0.56, 0.54, 0.50], [0.76, 0.74, 0.69], grain)
    shade = random.uniform(0.9, 1.06, (4, 4))
    tiles *= shade[(y * 4).astype(int), (x * 4).astype(int)][..., None]
    gap = np.minimum(np.minimum(x * 4 % 1, 1 - x * 4 % 1), np.minimum(y * 4 % 1, 1 - y * 4 % 1))
    tiles *= (0.45 + 0.55 * np.clip((gap - 0.008) / 0.02, 0, 1))[..., None]
    save_texture("tiles.jpg", tiles)
    save_bumps("tiles", np.clip(gap / 0.028, 0, 1) + grain * 0.35, 2.2)

    along = gaussian_filter(np.random.default_rng(3).standard_normal((size, size)), (1.5, 60), mode="wrap")
    along = (along - along.min()) / np.ptp(along)
    wood = blend([0.36, 0.21, 0.10], [0.70, 0.47, 0.26], along)
    board = (y * 4).astype(int)
    wood *= np.array([0.95, 1.08, 0.88, 1.02])[board][..., None]
    seam = np.minimum(y * 4 % 1, 1 - y * 4 % 1)
    wood *= (0.4 + 0.6 * np.clip(seam / 0.03, 0, 1))[..., None]
    save_texture("wood.jpg", wood)
    save_bumps("wood", np.clip(seam / 0.04, 0, 1) + along * 1.1, 2.5)

    # Two colours in slanted bands, so that the turning of a ball can be seen.
    veins = noise(size, [(10, 1), (3, 0.4)], 5)
    bands = np.sin((x * 3 + y * 1.0) * 2 * np.pi + (veins - 0.5) * 5)
    marble = blend([0.93, 0.92, 0.88], [0.05, 0.26, 0.45], np.clip(bands * 4 + 0.5, 0, 1))
    save_texture("marble.jpg", marble * (0.9 + 0.15 * veins[..., None]))


if __name__ == "__main__":
    (ASSETS / "models").mkdir(exist_ok=True)
    (ASSETS / "textures").mkdir(exist_ok=True)
    for make in (crate, coin, flag, tree, rock, lamp, textures):
        make()
