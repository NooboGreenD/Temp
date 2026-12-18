# -*- coding: utf-8 -*-
"""
Headless-проверка city_generator.py: подменяет модуль unreal заглушкой,
запускает генерацию и рисует топ-даун превью результата в SVG.

Запуск:  python3 Preview/build_preview.py
"""
import math
import os
import sys
import types

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, "Scripts", "city_generator.py")

# ------------------------------------------------------------------ unreal stub
RECORD = []          # (mesh, color, x, y, z, sx, sy, sz, yaw)


class Vector(object):
    def __init__(self, x=0.0, y=0.0, z=0.0):
        self.x, self.y, self.z = x, y, z


class Quat(object):
    def __init__(self, r=None):
        self.r = r


class Rotator(object):
    def __init__(self, roll=0.0, pitch=0.0, yaw=0.0, **kw):
        self.roll = kw.get("roll", roll)
        self.pitch = kw.get("pitch", pitch)
        self.yaw = kw.get("yaw", yaw)

    def quaternion(self):
        return Quat(self)


class Transform(object):
    def __init__(self):
        self.translation = Vector()
        self.rotation = Quat()
        self.scale3d = Vector(1, 1, 1)


class HISM(object):
    def __init__(self, name="hism"):
        self.name = name
        self.mesh = None

    def set_static_mesh(self, m):
        self.mesh = m

    def set_editor_property(self, k, v):
        if k == "static_mesh":
            self.mesh = v

    def set_collision_profile_name(self, n):
        pass

    def set_material(self, i, m):
        pass

    def add_instance(self, t, world_space=True):
        tr, sc, ro = t.translation, t.scale3d, t.rotation
        yaw = getattr(ro.r, "yaw", 0.0) if ro is not None and ro.r is not None else 0.0
        parts = self.name.split("__")
        mesh_key = parts[1] if len(parts) > 2 else "cube"
        color_key = parts[2] if len(parts) > 2 else "unknown"
        RECORD.append((mesh_key, color_key,
                       tr.x, tr.y, tr.z, sc.x, sc.y, sc.z, yaw))


class Actor(object):
    def __init__(self):
        self.tags = []
        self.components = []

    def set_actor_label(self, n):
        pass

    def add_instance_component(self, c):
        self.components.append(c)


class Subsystem(object):
    def spawn_actor_from_class(self, cls, loc, *a, **kw):
        return Actor()

    def get_all_level_actors(self):
        return []

    def destroy_actor(self, a):
        pass


def _noop(*a, **kw):
    return None


def _log(msg):
    print(msg)


unreal = types.ModuleType("unreal")
unreal.Vector = Vector
unreal.Rotator = Rotator
unreal.Transform = Transform
unreal.Name = lambda s: s
unreal.Actor = Actor
unreal.EditorActorSubsystem = Subsystem
unreal.HierarchicalInstancedStaticMeshComponent = HISM
unreal.MaterialInstanceConstant = object
unreal.MaterialInstanceConstantFactoryNew = object
unreal.LinearColor = lambda r, g, b, a: (r, g, b, a)
unreal.get_editor_subsystem = lambda cls: Subsystem()
unreal.load_asset = lambda p: p
unreal.new_object = lambda cls, outer=None, name="None": cls(name)
unreal.log = _log
unreal.log_warning = lambda m: print("WARN " + m)
unreal.log_error = lambda m: print("ERR  " + m)
unreal.EditorLevelLibrary = types.SimpleNamespace(
    spawn_actor_from_class=lambda *a, **k: Actor(),
    get_all_level_actors=lambda: [],
    destroy_actor=lambda a: None)


class _AssetLib(object):
    @staticmethod
    def does_asset_exist(p):
        return False

    @staticmethod
    def save_asset(p):
        return True


class _MatLib(object):
    @staticmethod
    def set_material_instance_parent(*a):
        return None

    @staticmethod
    def set_material_instance_vector_parameter_value(*a):
        raise RuntimeError("stub: no material params")

    @staticmethod
    def update_material_instance(*a):
        return None


unreal.EditorAssetLibrary = _AssetLib
unreal.MaterialEditingLibrary = _MatLib
unreal.AssetToolsHelpers = types.SimpleNamespace(
    get_asset_tools=lambda: types.SimpleNamespace(create_asset=lambda *a, **k: object()))
sys.modules["unreal"] = unreal

# ------------------------------------------------------------------ load module
src = open(SRC, encoding="utf-8").read().replace("AUTO_RUN = True", "AUTO_RUN = False")
mod = types.ModuleType("city_generator")
mod.__file__ = SRC
exec(compile(src, SRC, "exec"), mod.__dict__)

stats = mod.run()
print("STATS:", stats)

COLORS = mod.COLORS
DISTRICTS = mod.DISTRICTS
BY_NAME = {d["name"]: d for d in DISTRICTS}


def color_of(key):
    if key.startswith("b_"):
        d = BY_NAME.get(key[2:])
        return d["color"] if d else (0.6, 0.5, 0.4)
    if key.startswith("roof"):
        return COLORS.get(key, (0.4, 0.2, 0.15))
    return COLORS.get(key, (0.5, 0.5, 0.5))


R = mod.DEFAULTS["radius"]
W = 1450
SCALE = (W * 0.47) / R
CX = CY = W / 2.0


def tx(x):
    return CX + x * SCALE


def ty(y):
    return CY - y * SCALE


def hexc(c, k=1.0):
    r = max(0, min(255, int(255 * c[0] * k)))
    g = max(0, min(255, int(255 * c[1] * k)))
    b = max(0, min(255, int(255 * c[2] * k)))
    return "#%02x%02x%02x" % (r, g, b)


parts = []
parts.append(
    '<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">' % (W, W, W, W))
parts.append('<rect width="100%%" height="100%%" fill="#101418"/>')

for (mesh, ckey, x, y, z, sx, sy, sz, yaw) in RECORD:
    col = color_of(ckey)
    if ckey in ("ground",):
        continue
    if mesh.endswith("Plane.Plane"):
        w, h = sx * 100 * SCALE, sy * 100 * SCALE
        parts.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s" transform="rotate(%.1f %.1f %.1f)"/>'
                     % (tx(x) - w / 2, ty(y) - h / 2, w, h, hexc(col), -yaw, tx(x), ty(y)))
    elif mesh.endswith("Cube.Cube"):
        w, h = sx * 100 * SCALE, sy * 100 * SCALE
        # высота -> лёгкое осветление верхней грани
        k = 1.0 + min(0.55, (sz * 100.0) / 9000.0) * 0.35
        parts.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s" transform="rotate(%.1f %.1f %.1f)"/>'
                     % (tx(x) - w / 2, ty(y) - h / 2, w, h, hexc(col, k), -yaw, tx(x), ty(y)))
    else:
        rr = sx * 100 * SCALE
        parts.append('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="%s"/>'
                     % (tx(x), ty(y), rr, hexc(col, 1.0 + min(0.4, sz * 100 / 40000.0))))

# рамка-компас
parts.append('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="none" stroke="#2c3a46" stroke-width="2" stroke-dasharray="8 10"/>'
             % (CX, CY, R * SCALE * 0.955))
parts.append('<text x="24" y="40" fill="#7fa8c9" font-family="monospace" font-size="20">CITY GENERATOR v%s — seed %s</text>'
             % (mod.VERSION, mod.DEFAULTS["seed"]))
parts.append('<text x="24" y="68" fill="#4a6a84" font-family="monospace" font-size="15">R = %.0f m · sectors %d · instances %d</text>'
             % (R / 100.0, mod.DEFAULTS["sectors"], len(RECORD)))
parts.append("</svg>")

out = os.path.join(HERE, "generated_city.svg")
open(out, "w", encoding="utf-8").write("\n".join(parts))
print("SVG:", out, "shapes:", len(RECORD))
