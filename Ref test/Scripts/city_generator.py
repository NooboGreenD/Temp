# -*- coding: utf-8 -*-
"""
===============================================================================
 CITY GENERATOR v1.2  ·  blockout-генератор кругового города-форпоста
 Unreal Engine 5.8  ·  Python Editor Scripting
-------------------------------------------------------------------------------
 Референс: "Детализированная карта кругового города-форпоста"
 Воспроизводит: кольцевую стену с башнями и водными воротами, радиально-
 кольцевую сетку улиц, реку с дельтой и каналами, 6 районов с разной
 застройкой, цитадель с собором, дворцовый парк, арену, площадь с фонтаном,
 гавань у восточного канала.

 Использование (Output Log редактора):
     py "D:/CityGen/Scripts/city_generator.py"
     py "D:/CityGen/Scripts/city_generator.py" 42
 или из Python-консоли:
     import city_generator as cg
     cg.run(seed=42)
     cg.run(preset="fortress")
     cg.run(block_detail=0)      # лёгкий режим (для BP / слабых машин)
     cg.clear()

 Всё строится на примитивах движка (/Engine/BasicShapes) через
 Hierarchical Instanced Static Mesh.
===============================================================================
"""

import math
import random

try:
    import unreal
except Exception:  # позволяет проверять файл вне редактора
    unreal = None

VERSION = "1.2"

# -----------------------------------------------------------------------------
#  НАСТРОЙКИ ПО УМОЛЧАНИЮ
# -----------------------------------------------------------------------------
DEFAULTS = dict(
    seed=1337,
    radius=160000.0,          # радиус города, см (1.6 км => диаметр 3.2 км)
    sectors=18,               # число радиальных секторов
    # радиусы кольцевых улиц (доли R): ядро, 5 колец, стена
    rings=[0.055, 0.130, 0.240, 0.400, 0.580, 0.760, 0.955],
    ring_road_width=1600.0,   # ширина кольцевой улицы, см
    avenue_width=1650.0,      # ширина радиального проспекта, см
    street_gap=560.0,         # зазор между кварталами (переулок), см
    gate_angles=[0.0, 60.0, 120.0, 180.0, 240.0, 300.0],
    wall_radius=0.982,
    wall_height=2600.0,
    wall_thickness=2600.0,
    block_detail=2,           # 0 = одна коробка, 1 = периметр, 2 = периметр + дворы
    build_water=True,
    build_wall=True,
    build_landmarks=True,
    build_trees=True,
    use_colors=True,
    material_base="/Engine/BasicShapes/BasicShapeMaterial",
    material_param="Color",
    folder="/Game/CityGen/Materials",
    tag="CityGen",
    verbose=True,
)

# -----------------------------------------------------------------------------
#  РАЙОНЫ  (углы в градусах, против часовой стрелки, 0 = восток)
# -----------------------------------------------------------------------------
DISTRICTS = [
    dict(name="Парк-Двор", a0=25.0, a1=80.0, hmin=1500, hmax=2600, lot=6200, gap=1050, dens=0.80,
         color=(0.80, 0.73, 0.61), roof=(0.64, 0.34, 0.23)),
    dict(name="Верхний град", a0=80.0, a1=150.0, hmin=1700, hmax=3200, lot=5000, gap=780, dens=0.97,
         color=(0.79, 0.71, 0.58), roof=(0.58, 0.24, 0.17)),
    dict(name="Старый град", a0=150.0, a1=215.0, hmin=1000, hmax=2100, lot=3900, gap=620, dens=0.99,
         color=(0.74, 0.65, 0.52), roof=(0.55, 0.22, 0.16)),
    dict(name="Ремесленный", a0=215.0, a1=285.0, hmin=850, hmax=1700, lot=5600, gap=820, dens=0.93,
         color=(0.72, 0.64, 0.50), roof=(0.50, 0.38, 0.26)),
    dict(name="Гавань", a0=285.0, a1=330.0, hmin=800, hmax=1500, lot=6800, gap=1000, dens=0.85,
         color=(0.70, 0.68, 0.62), roof=(0.42, 0.42, 0.44)),
    dict(name="Новый град", a0=330.0, a1=385.0, hmin=1400, hmax=2700, lot=5400, gap=860, dens=0.92,
         color=(0.82, 0.74, 0.61), roof=(0.66, 0.32, 0.20)),
]

# -----------------------------------------------------------------------------
#  РЕКИ И КАНАЛЫ  (нормированные координаты: 1.0 = радиус города)
# -----------------------------------------------------------------------------
RIVERS = [
    dict(name="river", width=3400.0, pts=[
        (-0.86, 1.02), (-0.74, 0.82), (-0.60, 0.62), (-0.46, 0.42),
        (-0.33, 0.24), (-0.19, 0.10), (-0.04, 0.01), (0.02, -0.20),
        (0.04, -0.46), (0.05, -0.74), (0.06, -1.06)]),
    dict(name="canal_east", width=2500.0, pts=[
        (-0.02, 0.01), (0.16, 0.03), (0.36, 0.04), (0.58, 0.05),
        (0.80, 0.07), (1.06, 0.09)]),
    dict(name="canal_se", width=2000.0, pts=[
        (0.03, -0.26), (0.20, -0.40), (0.38, -0.56), (0.56, -0.76), (0.68, -1.04)]),
]

# -----------------------------------------------------------------------------
#  ЛАНДМАРКИ  (x, y, радиус) в долях R
# -----------------------------------------------------------------------------
CITADEL = (-0.16, 0.60, 0.135)
PALACE  = (0.38, 0.46, 0.150)
ARENA   = (0.31, -0.09, 0.046)
PLAZA   = (0.12, -0.42, 0.034)
HARBOR  = (0.46, -0.62, 0.070)

MESH = {
    "cube": "/Engine/BasicShapes/Cube.Cube",
    "cyl": "/Engine/BasicShapes/Cylinder.Cylinder",
    "cone": "/Engine/BasicShapes/Cone.Cone",
    "sphere": "/Engine/BasicShapes/Sphere.Sphere",
    "plane": "/Engine/BasicShapes/Plane.Plane",
}

COLORS = {
    "ground": (0.30, 0.27, 0.22),
    "park":   (0.24, 0.35, 0.17),
    "road":   (0.47, 0.45, 0.41),
    "plaza":  (0.58, 0.55, 0.48),
    "water":  (0.16, 0.33, 0.42),
    "wall":   (0.30, 0.28, 0.26),
    "tower":  (0.25, 0.23, 0.22),
    "bridge": (0.55, 0.52, 0.45),
    "tree":   (0.14, 0.30, 0.12),
    "roof_a": (0.45, 0.19, 0.14),
    "roof_b": (0.31, 0.29, 0.27),
    "gold":   (0.74, 0.60, 0.24),
    "stone":  (0.66, 0.62, 0.54),
}


# =============================================================================
#  МАТЕМАТИКА
# =============================================================================
def clamp(v, a, b):
    return a if v < a else (b if v > b else v)


def lerp(a, b, t):
    return a + (b - a) * t


def polar(r, deg):
    a = math.radians(deg)
    return (r * math.cos(a), r * math.sin(a))


def dist(a, b):
    return math.hypot(b[0] - a[0], b[1] - a[1])


def yaw_to(a, b):
    return math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))


def catmull_point(p0, p1, p2, p3, t):
    t2 = t * t
    t3 = t2 * t
    x = 0.5 * ((2 * p1[0]) + (-p0[0] + p2[0]) * t +
               (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * t2 +
               (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * t3)
    y = 0.5 * ((2 * p1[1]) + (-p0[1] + p2[1]) * t +
               (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * t2 +
               (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * t3)
    return (x, y)


def catmull_rom(pts, per_seg=10):
    p = [pts[0]] + list(pts) + [pts[-1]]
    out = []
    for i in range(len(p) - 3):
        p0, p1, p2, p3 = p[i], p[i + 1], p[i + 2], p[i + 3]
        for s in range(per_seg):
            out.append(catmull_point(p0, p1, p2, p3, s / float(per_seg)))
    out.append(pts[-1])
    return out


def seg_point_dist(a, b, p):
    ax, ay = a
    bx, by = b
    dx, dy = bx - ax, by - ay
    l2 = dx * dx + dy * dy
    if l2 < 1e-9:
        return math.hypot(p[0] - ax, p[1] - ay)
    t = clamp(((p[0] - ax) * dx + (p[1] - ay) * dy) / l2, 0.0, 1.0)
    return math.hypot(p[0] - (ax + dx * t), p[1] - (ay + dy * t))


def resample(pts, step):
    if len(pts) < 2:
        return list(pts)
    out = [pts[0]]
    acc = 0.0
    for i in range(1, len(pts)):
        a, b = pts[i - 1], pts[i]
        seg = dist(a, b)
        if seg <= 1e-6:
            continue
        pos = 0.0
        while acc + (seg - pos) >= step:
            pos += step - acc
            t = pos / seg
            out.append((lerp(a[0], b[0], t), lerp(a[1], b[1], t)))
            acc = 0.0
        acc += seg - pos
    if dist(out[-1], pts[-1]) > step * 0.35:
        out.append(pts[-1])
    return out


# =============================================================================
#  РАСТРОВЫЕ МАСКИ
# =============================================================================
class Mask(object):
    def __init__(self, half_extent, cell):
        self.half = float(half_extent)
        self.cell = float(cell)
        self.n = int(2 * self.half / self.cell) + 2
        self.data = bytearray(self.n * self.n)

    def _range(self, x, y, ex, ey):
        i0 = int((x - ex + self.half) / self.cell)
        i1 = int((x + ex + self.half) / self.cell)
        j0 = int((y - ey + self.half) / self.cell)
        j1 = int((y + ey + self.half) / self.cell)
        return (int(clamp(i0, 0, self.n - 1)), int(clamp(i1, 0, self.n - 1)),
                int(clamp(j0, 0, self.n - 1)), int(clamp(j1, 0, self.n - 1)))

    def mark_circle(self, x, y, r):
        i0, i1, j0, j1 = self._range(x, y, r, r)
        r2 = r * r
        n = self.n
        for i in range(i0, i1 + 1):
            cx = -self.half + (i + 0.5) * self.cell
            dx = cx - x
            base = i * n
            for j in range(j0, j1 + 1):
                cy = -self.half + (j + 0.5) * self.cell
                dy = cy - y
                if dx * dx + dy * dy <= r2:
                    self.data[base + j] = 1

    def mark_segment(self, a, b, half_width, step=None):
        step = step or max(self.cell, 300.0)
        n = max(1, int(dist(a, b) / step))
        for k in range(n + 1):
            t = k / float(n)
            self.mark_circle(lerp(a[0], b[0], t), lerp(a[1], b[1], t), half_width)

    def test(self, x, y, ex=0.0, ey=0.0):
        i0, i1, j0, j1 = self._range(x, y, ex, ey)
        n = self.n
        d = self.data
        for i in range(i0, i1 + 1):
            base = i * n
            for j in range(j0, j1 + 1):
                if d[base + j]:
                    return True
        return False

    def mark_rect(self, x, y, ex, ey):
        i0, i1, j0, j1 = self._range(x, y, ex, ey)
        n = self.n
        for i in range(i0, i1 + 1):
            base = i * n
            for j in range(j0, j1 + 1):
                self.data[base + j] = 1


# =============================================================================
#  ГЕНЕРАТОР
# =============================================================================
class CityBuilder(object):
    def __init__(self, cfg=None):
        self.cfg = dict(DEFAULTS)
        if cfg:
            self.cfg.update(cfg)
        self.R = float(self.cfg["radius"])
        self.rng = random.Random(int(self.cfg["seed"]))
        self.kit = None
        self.actor = None
        self.occ = None
        self.water = None
        self.zones = []
        self.rivers = []
        self.bridges = []
        self.stats = {}
        self._meshes = {}
        self._mats = {}
        self._warned = set()
        self.wp = [self.rng.uniform(0.0, 6.283) for _ in range(4)]

    # ---------------------------------------------------------------- utils
    def log(self, msg):
        if self.cfg["verbose"]:
            unreal.log("[CityGen] " + msg)

    def warn(self, msg):
        unreal.log_warning("[CityGen] " + msg)

    def bump(self, key, n=1):
        self.stats[key] = self.stats.get(key, 0) + n

    def rnd(self, a, b):
        return self.rng.uniform(a, b)

    def chance(self, p):
        return self.rng.random() < p

    def warp(self, x, y):
        """Плавная деформация: делает кольца и лучи живыми, гасится у стены."""
        R = self.R
        k = clamp((0.985 - math.hypot(x, y) / R) / 0.13, 0.0, 1.0)
        if k <= 0.001:
            return (x, y)
        a, b = 0.013 * R, 0.006 * R
        dx = a * math.sin(y / (0.24 * R) + self.wp[0]) + b * math.sin((x + y) / (0.105 * R) + self.wp[1])
        dy = a * math.cos(x / (0.20 * R) + self.wp[2]) + b * math.cos((x - y) / (0.135 * R) + self.wp[3])
        return (x + dx * k, y + dy * k)

    def district_at(self, angle_deg):
        a = angle_deg % 360.0
        for d in DISTRICTS:
            if d["a0"] <= a < d["a1"]:
                return d
        return DISTRICTS[0]

    # ---------------------------------------------------------------- scene
    def get_subsystem(self):
        try:
            return unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        except Exception:
            return None

    def mesh(self, key):
        if key not in self._meshes:
            self._meshes[key] = unreal.load_asset(MESH[key])
        return self._meshes[key]

    def color_for(self, key):
        """Цвет по ключу: базовые из COLORS, районные — b_<район> / r_<район>."""
        if key in COLORS:
            return COLORS[key]
        if len(key) > 2 and key[1] == "_":
            for d in DISTRICTS:
                if d["name"] == key[2:]:
                    return d["color"] if key[0] == "b" else d["roof"]
        return None

    def material(self, key):
        if not self.cfg["use_colors"]:
            return None
        if key in self._mats:
            return self._mats[key]
        self._mats[key] = None
        rgb = self.color_for(key)
        if rgb is None:
            return None
        base = unreal.load_asset(self.cfg["material_base"])
        if base is None:
            return None
        try:
            folder = self.cfg["folder"]
            name = "MI_City_" + key
            path = folder + "/" + name
            if unreal.EditorAssetLibrary.does_asset_exist(path):
                mi = unreal.load_asset(path)
            else:
                factory = unreal.MaterialInstanceConstantFactoryNew()
                tools = unreal.AssetToolsHelpers.get_asset_tools()
                mi = tools.create_asset(name, folder, unreal.MaterialInstanceConstant, factory)
                unreal.MaterialEditingLibrary.set_material_instance_parent(mi, base)
                ok = False
                for param in (self.cfg["material_param"], "Color", "BaseColor", "DiffuseColor"):
                    ok = unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
                        mi, param, unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
                    if ok:
                        break
                unreal.MaterialEditingLibrary.update_material_instance(mi)
                unreal.EditorAssetLibrary.save_asset(path)
                if not ok and "color" not in self._warned:
                    self._warned.add("color")
                    self.warn("Базовый материал не имеет параметра цвета — "
                              "блокинг будет серым (см. README §4).")
            self._mats[key] = mi
        except Exception as exc:
            if "mat" not in self._warned:
                self._warned.add("mat")
                self.warn("Не удалось создать материалы (%s) — фолбэк на дефолт." % exc)
        return self._mats[key]

    def spawn(self):
        subsystem = self.get_subsystem()
        if subsystem is not None:
            self.actor = subsystem.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
        if self.actor is None:
            self.actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
        try:
            self.actor.set_actor_label("CityGen_" + str(self.cfg["seed"]))
            self.actor.tags = [unreal.Name(self.cfg["tag"])]
        except Exception:
            pass
        return self.actor

    def component(self, mesh_key, color_key):
        ck = mesh_key + "|" + color_key
        if ck in self.kit:
            return self.kit[ck]
        comp = unreal.new_object(unreal.HierarchicalInstancedStaticMeshComponent,
                                 self.actor, "HISM__%s__%s" % (mesh_key, color_key))
        try:
            self.actor.add_instance_component(comp)
        except Exception:
            pass
        try:
            comp.set_static_mesh(self.mesh(mesh_key))
        except Exception:
            try:
                comp.set_editor_property("static_mesh", self.mesh(mesh_key))
            except Exception:
                pass
        try:
            comp.set_collision_profile_name("NoCollision")
        except Exception:
            pass
        mat = self.material(color_key)
        if mat is not None:
            try:
                comp.set_material(0, mat)
            except Exception:
                pass
        self.kit[ck] = comp
        return comp

    def add_instance(self, mesh_key, color_key, x, y, z, sx, sy, sz, yaw=0.0):
        comp = self.component(mesh_key, color_key)
        t = unreal.Transform()
        t.translation = unreal.Vector(x, y, z)
        t.rotation = unreal.Rotator(pitch=0.0, yaw=yaw, roll=0.0).quaternion()
        t.scale3d = unreal.Vector(sx, sy, sz)
        comp.add_instance(t, world_space=True)
        self.bump("instances")
        return comp

    # ---- примитивы (размеры в см, z = низ объекта) ----
    def box(self, color, x, y, z, w, d, h, yaw=0.0):
        self.add_instance("cube", color, x, y, z + h * 0.5, w / 100.0, d / 100.0, h / 100.0, yaw)

    def cyl(self, color, x, y, z, dia, h):
        self.add_instance("cyl", color, x, y, z + h * 0.5, dia / 100.0, dia / 100.0, h / 100.0, 0.0)

    def cone(self, color, x, y, z, dia, h):
        self.add_instance("cone", color, x, y, z + h * 0.5, dia / 100.0, dia / 100.0, h / 100.0, 0.0)

    def sphere(self, color, x, y, z, dia):
        self.add_instance("sphere", color, x, y, z + dia * 0.5,
                          dia / 100.0, dia / 100.0, dia / 100.0, 0.0)

    def plane(self, color, x, y, z, w, d, yaw=0.0):
        self.add_instance("plane", color, x, y, z, w / 100.0, d / 100.0, 1.0, yaw)

    # ---------------------------------------------------------------- setup
    def make_rivers(self):
        out = []
        for rv in RIVERS:
            pts = [(p[0] * self.R, p[1] * self.R) for p in rv["pts"]]
            line = [self.warp(p[0], p[1]) for p in resample(catmull_rom(pts, 12), 900.0)]
            out.append(dict(name=rv["name"], width=rv["width"], pts=line))
        return out

    def make_zones(self):
        zones = []
        for name, (nx, ny, nr) in (("Цитадель", CITADEL), ("Дворец", PALACE),
                                   ("Арена", ARENA), ("Площадь", PLAZA),
                                   ("Гавань", HARBOR)):
            zones.append(dict(name=name, x=nx * self.R, y=ny * self.R, r=nr * self.R))
        return zones

    def in_zone(self, x, y, pad=0.0):
        for z in self.zones:
            if math.hypot(x - z["x"], y - z["y"]) < z["r"] + pad:
                return True
        return False

    # ---------------------------------------------------------------- clear
    def clear(self):
        removed = 0
        subsystem = self.get_subsystem()
        try:
            actors = subsystem.get_all_level_actors() if subsystem is not None \
                else unreal.EditorLevelLibrary.get_all_level_actors()
        except Exception:
            actors = []
        tag = str(self.cfg["tag"])
        for a in actors:
            try:
                if tag in [str(t) for t in a.tags]:
                    if subsystem is not None:
                        subsystem.destroy_actor(a)
                    else:
                        unreal.EditorLevelLibrary.destroy_actor(a)
                    removed += 1
            except Exception:
                pass
        return removed

    # ---------------------------------------------------------------- water
    def build_water(self):
        if not self.cfg["build_water"]:
            return
        self.log("Слой 3/9: река, дельта и каналы")
        for rv in self.rivers:
            pts = rv["pts"]
            half = rv["width"] * 0.5
            for i in range(1, len(pts)):
                a, b = pts[i - 1], pts[i]
                seg = dist(a, b)
                if seg < 1.0:
                    continue
                yaw = yaw_to(a, b)
                mx, my = (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5
                self.box("water", mx, my, 0.0, seg + 280.0, rv["width"], 40.0, yaw)
                nx = math.cos(math.radians(yaw + 90.0))
                ny = math.sin(math.radians(yaw + 90.0))
                for s in (-1.0, 1.0):
                    self.box("wall", mx + nx * s * (half + 170.0), my + ny * s * (half + 170.0),
                             0.0, seg + 40.0, 340.0, 150.0, yaw)

    # ------------------------------------------------------------ landmarks
    def build_landmarks(self):
        if not self.cfg["build_landmarks"]:
            return
        self.log("Слой 5/9: цитадель, дворец, арена, площадь, гавань")
        self.landmark_citadel()
        self.landmark_palace()
        self.landmark_arena()
        self.landmark_plaza()
        self.landmark_harbor()

    def landmark_citadel(self):
        cx, cy = CITADEL[0] * self.R, CITADEL[1] * self.R
        r = CITADEL[2] * self.R
        self.cyl("ground", cx, cy, -90.0, r * 2.04, 180.0)
        self.cyl("plaza", cx, cy, 0.0, r * 1.55, 60.0)

        # куртина с башнями и двумя воротами (север/юг)
        n = 72
        for i in range(n):
            a0 = 360.0 * i / n
            a1 = 360.0 * (i + 1) / n
            am = 0.5 * (a0 + a1)
            if abs(((am - 90.0 + 540.0) % 360.0) - 180.0) < 7.0:
                continue
            if abs(((am - 270.0 + 540.0) % 360.0) - 180.0) < 7.0:
                continue
            p0 = (cx + r * math.cos(math.radians(a0)), cy + r * math.sin(math.radians(a0)))
            p1 = (cx + r * math.cos(math.radians(a1)), cy + r * math.sin(math.radians(a1)))
            self.box("wall", (p0[0] + p1[0]) * 0.5, (p0[1] + p1[1]) * 0.5, 0.0,
                     dist(p0, p1) + 240.0, 1400.0, 1700.0, yaw_to(p0, p1))
        for k in range(10):
            a = 360.0 * k / 10.0 + 18.0
            tx, ty = cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a))
            self.cyl("tower", tx, ty, 0.0, 1700.0, 2300.0)
            self.cone("roof_a", tx, ty, 2300.0, 2000.0, 1100.0)

        # собор: неф + трансепт + апсида + два фронтальных столпа + шпиль
        s = r / 15000.0
        self.box("stone", cx, cy - 900.0 * s, 0.0, 9200.0 * s, 3600.0 * s, 4200.0 * s)
        self.box("stone", cx - 1500.0 * s, cy + 500.0 * s, 0.0, 3000.0 * s, 6000.0 * s, 3600.0 * s)
        self.cyl("stone", cx, cy - 5200.0 * s, 0.0, 3800.0 * s, 3400.0 * s)
        self.cyl("roof_a", cx, cy - 5200.0 * s, 3400.0 * s, 4000.0 * s, 700.0 * s)
        for sx in (-1.0, 1.0):
            tx = cx + sx * 4300.0 * s
            self.box("stone", tx, cy + 1300.0 * s, 0.0, 1900.0 * s, 1900.0 * s, 6600.0 * s)
            self.cone("roof_a", tx, cy + 1300.0 * s, 6600.0 * s, 2300.0 * s, 3400.0 * s)
            self.cone("gold", tx, cy + 1300.0 * s, 9700.0 * s, 400.0 * s, 900.0 * s)
        self.box("roof_a", cx, cy - 900.0 * s, 4200.0 * s, 9400.0 * s, 3700.0 * s, 200.0)
        self.cyl("stone", cx, cy + 200.0 * s, 4200.0 * s, 4200.0 * s, 1400.0 * s)
        self.sphere("gold", cx, cy + 200.0 * s, 5600.0 * s, 1900.0 * s)
        self.cone("gold", cx, cy + 200.0 * s, 6400.0 * s, 500.0 * s, 2200.0 * s)

        # каре епископа и казармы
        self.box("stone", cx + 4600.0 * s, cy + 3400.0 * s, 0.0, 5200.0 * s, 2600.0 * s, 1900.0 * s, 12.0)
        self.box("roof_a", cx + 4600.0 * s, cy + 3400.0 * s, 1900.0 * s, 5300.0 * s, 2700.0 * s, 200.0, 12.0)
        self.box("stone", cx - 5200.0 * s, cy + 2900.0 * s, 0.0, 4600.0 * s, 2200.0 * s, 1600.0 * s, -8.0)
        self.box("roof_a", cx - 5200.0 * s, cy + 2900.0 * s, 1600.0 * s, 4700.0 * s, 2300.0 * s, 180.0, -8.0)

        # внутренняя застройка кольцом
        for k in range(22):
            a = 360.0 * k / 22.0 + 8.0
            if abs(((a - 90.0 + 540.0) % 360.0) - 180.0) < 12.0:
                continue
            if abs(((a - 270.0 + 540.0) % 360.0) - 180.0) < 12.0:
                continue
            bx = cx + r * 0.80 * math.cos(math.radians(a))
            by = cy + r * 0.80 * math.sin(math.radians(a))
            w = 3400.0 * s
            self.box("b_Верхний град", bx, by, 0.0, w, 1500.0 * s, self.rnd(1300.0, 2100.0) * s, a + 90.0)
            self.box("r_Верхний град", bx, by, 1500.0 * s, w * 0.96, 1500.0 * s, 130.0, a + 90.0)

        # площадь перед собором
        self.cyl("plaza", cx, cy - 1800.0 * s, 20.0, 6200.0 * s, 120.0)

    def landmark_palace(self):
        cx, cy = PALACE[0] * self.R, PALACE[1] * self.R
        r = PALACE[2] * self.R
        s = r / 16500.0

        self.cyl("park", cx, cy, -40.0, r * 2.06, 110.0)
        # регулярный парк: радиальные и кольцевые аллеи
        for k in range(8):
            a = 22.5 + 45.0 * k
            p = (cx + r * 0.98 * math.cos(math.radians(a)), cy + r * 0.98 * math.sin(math.radians(a)))
            self.box("plaza", (cx + p[0]) * 0.5, (cy + p[1]) * 0.5, 60.0, r * 0.98, 380.0, 90.0,
                     yaw_to((cx, cy), p))
        for rr in (0.34, 0.66, 0.94):
            n = 48
            for i in range(n):
                a0 = 360.0 * i / n
                a1 = 360.0 * (i + 1) / n
                p0 = (cx + r * rr * math.cos(math.radians(a0)), cy + r * rr * math.sin(math.radians(a0)))
                p1 = (cx + r * rr * math.cos(math.radians(a1)), cy + r * rr * math.sin(math.radians(a1)))
                self.box("plaza", (p0[0] + p1[0]) * 0.5, (p0[1] + p1[1]) * 0.5, 60.0,
                         dist(p0, p1) + 60.0, 320.0, 90.0, yaw_to(p0, p1))

        # дворец
        self.box("stone", cx, cy + 1400.0 * s, 0.0, 9800.0 * s, 3400.0 * s, 2400.0 * s)
        self.box("stone", cx - 4200.0 * s, cy + 3600.0 * s, 0.0, 3000.0 * s, 2600.0 * s, 2000.0 * s)
        self.box("stone", cx + 4200.0 * s, cy + 3600.0 * s, 0.0, 3000.0 * s, 2600.0 * s, 2000.0 * s)
        self.box("roof_a", cx, cy + 1400.0 * s, 2400.0 * s, 9900.0 * s, 3500.0 * s, 200.0)
        self.cyl("stone", cx, cy + 1400.0 * s, 2400.0 * s, 2200.0 * s, 1600.0 * s)
        self.sphere("gold", cx, cy + 1400.0 * s, 3800.0 * s, 2200.0 * s)
        for sx in (-1.0, 1.0):
            self.box("stone", cx + sx * 5400.0 * s, cy - 600.0 * s, 0.0, 2200.0 * s, 5400.0 * s, 1700.0 * s)
            self.box("roof_a", cx + sx * 5400.0 * s, cy - 600.0 * s, 1700.0 * s, 2300.0 * s, 5500.0 * s, 180.0)

        # фонтаны и боскеты
        for sx in (-1.0, 1.0):
            fx = cx + sx * r * 0.34
            fy = cy - r * 0.42
            self.cyl("stone", fx, fy, 60.0, 1900.0 * s, 300.0)
            self.cyl("water", fx, fy, 340.0, 1600.0 * s, 40.0)
            self.cone("water", fx, fy, 370.0, 500.0 * s, 800.0)
        for k in range(40):
            a = self.rnd(0.0, 360.0)
            rr = r * self.rnd(0.30, 0.97)
            tx, ty = cx + rr * math.cos(math.radians(a)), cy + rr * math.sin(math.radians(a))
            if abs(tx - cx) < r * 0.62 and abs(ty - cy - 1400.0 * s) < r * 0.30:
                continue
            self.tree(tx, ty, self.rnd(0.8, 1.25))

        # оранжерея и конюшни
        self.box("stone", cx + r * 0.72, cy - r * 0.62, 0.0, 2600.0 * s, 1600.0 * s, 1200.0 * s, 30.0)
        self.box("roof_a", cx + r * 0.72, cy - r * 0.62, 1200.0 * s, 2700.0 * s, 1700.0 * s, 160.0, 30.0)

    def landmark_arena(self):
        cx, cy = ARENA[0] * self.R, ARENA[1] * self.R
        r = ARENA[2] * self.R
        self.cyl("plaza", cx, cy, -60.0, r * 2.30, 140.0)
        self.cyl("wall", cx, cy, 0.0, r * 2.00, 1700.0)
        self.cyl("tower", cx, cy, 0.0, r * 1.66, 2100.0)
        self.cyl("wall", cx, cy, 0.0, r * 1.30, 2500.0)
        self.cyl("plaza", cx, cy, 0.0, r * 0.96, 2600.0)
        self.cyl("park", cx, cy, 0.0, r * 0.86, 2700.0)
        for k in range(20):
            a = 360.0 * k / 20.0 + 9.0
            px = cx + r * 1.90 * math.cos(math.radians(a))
            py = cy + r * 1.90 * math.sin(math.radians(a))
            self.box("tower", px, py, 0.0, 800.0, 800.0, 2400.0, a)
        # входные порталы
        for a in (0.0, 180.0):
            px = cx + r * 2.10 * math.cos(math.radians(a))
            py = cy + r * 2.10 * math.sin(math.radians(a))
            self.box("stone", px, py, 0.0, 900.0, 2600.0, 2000.0, a)

    def landmark_plaza(self):
        cx, cy = PLAZA[0] * self.R, PLAZA[1] * self.R
        r = PLAZA[2] * self.R
        self.cyl("plaza", cx, cy, -40.0, r * 2.10, 120.0)
        self.cyl("stone", cx, cy, 0.0, r * 0.78, 340.0)
        self.cyl("water", cx, cy, 300.0, r * 0.66, 50.0)
        self.cone("water", cx, cy, 340.0, r * 0.18, 1500.0)
        self.sphere("gold", cx, cy, 1600.0, 340.0)
        for k in range(10):
            a = 36.0 * k
            px = cx + r * 0.90 * math.cos(math.radians(a))
            py = cy + r * 0.90 * math.sin(math.radians(a))
            self.cyl("stone", px, py, 0.0, 280.0, 1000.0)

    def landmark_harbor(self):
        cx, cy = HARBOR[0] * self.R, HARBOR[1] * self.R
        r = HARBOR[2] * self.R
        # причалы вдоль восточного канала
        for s in (-1.0, 1.0):
            self.box("stone", cx, cy + s * r * 0.55, 0.0, r * 1.85, 800.0, 170.0)
        for i in range(4):
            bx = cx - r * 0.85 + i * r * 0.56
            self.box("wall", bx, cy + r * 1.02, 0.0, 2400.0, 1600.0, 1000.0)
            self.box("roof_b", bx, cy + r * 1.02, 1000.0, 2500.0, 1700.0, 140.0)
        for i in range(3):
            bx = cx - r * 0.72 + i * r * 0.72
            by = cy - r * 0.95
            self.box("tower", bx, by, 0.0, 300.0, 300.0, 2400.0)
            self.box("tower", bx + 600.0, by, 2400.0, 1500.0, 260.0, 260.0)

    # ---------------------------------------------------------------- wall
    def build_wall(self):
        if not self.cfg["build_wall"]:
            return
        self.log("Слой 1/9: стена, башни, ворота, водные ворота")
        R = self.R
        wr = R * self.cfg["wall_radius"]
        th = self.cfg["wall_thickness"]
        h = self.cfg["wall_height"]
        gates = sorted(self.cfg["gate_angles"])
        gap_m = 3400.0

        n = max(240, int(2 * math.pi * wr / 2000.0))
        for i in range(n):
            a0 = 360.0 * i / n
            a1 = 360.0 * (i + 1) / n
            p0 = polar(wr, a0)
            p1 = polar(wr, a1)
            mx, my = (p0[0] + p1[0]) * 0.5, (p0[1] + p1[1]) * 0.5
            ang = math.degrees(math.atan2(my, mx)) % 360.0
            if self._near_gate(ang, wr, gap_m):
                continue
            self.box("wall", mx, my, 0.0, dist(p0, p1) + 260.0, th, h, yaw_to(p0, p1))
            if i % 2 == 0:
                self.box("tower", mx, my, 0.0, dist(p0, p1) + 300.0, th * 1.25, h * 0.42,
                         yaw_to(p0, p1))

        for i in range(44):
            a = 360.0 * i / 44.0 + 4.1
            if self._near_gate(a, wr, gap_m + 900.0):
                continue
            p = polar(wr, a)
            self.cyl("tower", p[0], p[1], 0.0, 1900.0, h + 1100.0)
            self.cone("roof_a", p[0], p[1], h + 1100.0, 2200.0, 1200.0)

        for g in gates:
            p = polar(wr, g)
            rad = math.radians(g)
            tx, ty = math.cos(rad + math.pi * 0.5), math.sin(rad + math.pi * 0.5)
            for s in (-1.0, 1.0):
                gx, gy = p[0] + tx * s * (gap_m + 1000.0), p[1] + ty * s * (gap_m + 1000.0)
                self.cyl("tower", gx, gy, 0.0, 2300.0, h + 1600.0)
                self.cone("roof_a", gx, gy, h + 1600.0, 2600.0, 1400.0)
            self.box("wall", p[0], p[1], h * 0.60, 2200.0, gap_m * 2.0, 1000.0, g)
            self.box("wall", p[0], p[1], h * 0.60 + 1000.0, 1700.0, gap_m * 2.0, 600.0, g)
            # привратная площадь
            inner = polar(wr - 6000.0, g)
            self.cyl("plaza", inner[0], inner[1], 0.0, 5200.0, 100.0)

        # водные ворота: башни по берегам там, где вода пересекает стену
        for rv in self.rivers:
            for i in range(1, len(rv["pts"])):
                a, b = rv["pts"][i - 1], rv["pts"][i]
                ra, rb = math.hypot(*a), math.hypot(*b)
                if ra < wr or rb > wr:
                    continue
                yaw = yaw_to(a, b)
                nx = math.cos(math.radians(yaw + 90.0))
                ny = math.sin(math.radians(yaw + 90.0))
                half = rv["width"] * 0.5 + 900.0
                for s in (-1.0, 1.0):
                    self.cyl("tower", b[0] + nx * s * half, b[1] + ny * s * half, 0.0, 2200.0, h + 1500.0)
                    self.cone("roof_a", b[0] + nx * s * half, b[1] + ny * s * half, h + 1500.0,
                              2400.0, 1300.0)

    def _near_gate(self, ang, wr, gap_m):
        for g in self.cfg["gate_angles"]:
            d = abs(((ang - g + 540.0) % 360.0) - 180.0)
            if d * math.pi / 180.0 * wr < gap_m:
                return True
        return False

    def water_width_at(self, x, y, maxd=12000.0):
        """Ширина ближайшего водного русла (0, если рядом нет воды)."""
        best, bd = 0.0, maxd
        for rv in self.rivers:
            pts = rv["pts"]
            for i in range(1, len(pts)):
                d = seg_point_dist(pts[i - 1], pts[i], (x, y))
                if d < bd:
                    bd, best = d, rv["width"]
        return best

    # ---------------------------------------------------------------- roads
    def build_roads(self):
        self.log("Слой 2/9: кольцевые улицы и радиальные проспекты")
        R = self.R
        gate_set = set(int(g) % 360 for g in self.cfg["gate_angles"])

        for idx, rr in enumerate(self.cfg["rings"][1:]):
            radius = rr * R
            width = self.cfg["ring_road_width"] * (1.20 if idx in (1, 3) else 1.0)
            n = max(48, int(2 * math.pi * radius / 2000.0))
            phase = self.rnd(0.0, 6.28)
            pts = []
            for k in range(n + 1):
                a = 360.0 * k / n
                wob = 1.0 + 0.010 * math.sin(math.radians(a) * 3.0 + phase) \
                          + 0.006 * math.sin(math.radians(a) * 7.0 + phase * 1.7)
                pts.append(polar(radius * wob, a))
            self.lay_road(pts, width)

        sectors = int(self.cfg["sectors"])
        for j in range(sectors):
            base = 360.0 * j / sectors
            curve = self.rnd(-4.0, 4.0)
            major = int(round(base)) % 360 in gate_set
            width = self.cfg["avenue_width"] * (1.55 if major else 1.0)
            r0 = self.cfg["rings"][1] * R * 0.92
            r1 = self.cfg["rings"][-1] * R
            pts = []
            steps = max(10, int((r1 - r0) / 1800.0))
            for k in range(steps + 1):
                t = k / float(steps)
                a = base + curve * math.sin(t * math.pi) * (0.5 if major else 1.0)
                pts.append(polar(lerp(r0, r1, t), a))
            self.lay_road(pts, width)

        # пара переулков внутри каждого сектора (второй уровень иерархии)
        for j in range(sectors):
            for frac in (0.34, 0.68):
                base = 360.0 * (j + frac) / sectors
                r0 = self.cfg["rings"][2] * R
                r1 = self.cfg["rings"][-1] * R * 0.985
                pts = [polar(lerp(r0, r1, k / 14.0), base + self.rnd(-1.5, 1.5)) for k in range(15)]
                self.lay_road(pts, self.cfg["street_gap"] * 1.1)

    def lay_road(self, pts, width):
        z = 55.0
        pts = [self.warp(p[0], p[1]) for p in pts]
        for i in range(1, len(pts)):
            a, b = pts[i - 1], pts[i]
            seg = dist(a, b)
            if seg < 5.0:
                continue
            yaw = yaw_to(a, b)
            mx, my = (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5
            if self.water is not None and self.water.test(mx, my, 150.0, width * 0.30):
                if not self.water.test(a[0], a[1], 150.0, 150.0) or \
                        not self.water.test(b[0], b[1], 150.0, 150.0):
                    self.bridges.append((mx, my, yaw, width))
                continue
            self.box("road", mx, my, z, seg + 140.0, width, 70.0, yaw)

    def build_bridges(self):
        if not self.bridges:
            return
        self.log("Слой 4/9: мосты")
        used = []
        for (x, y, yaw, width) in self.bridges:
            if any(math.hypot(x - u[0], y - u[1]) < 6400.0 for u in used):
                continue
            used.append((x, y))
            ww = self.water_width_at(x, y) or 3000.0
            L = clamp(ww * 1.15 + 3200.0, 4200.0, 16000.0)
            self.box("bridge", x, y, 190.0, L, width * 1.08, 300.0, yaw)
            nx = math.cos(math.radians(yaw + 90.0))
            ny = math.sin(math.radians(yaw + 90.0))
            for s in (-1.0, 1.0):
                self.box("bridge", x + nx * s * width * 0.54, y + ny * s * width * 0.54,
                         480.0, L, 240.0, 320.0, yaw)
                for e in (-1.0, 1.0):
                    px = x + math.cos(math.radians(yaw)) * e * (L * 0.38)
                    py = y + math.sin(math.radians(yaw)) * e * (L * 0.38)
                    self.cyl("wall", px, py, 0.0, 1600.0, 380.0)

    # ---------------------------------------------------------------- blocks
    def build_blocks(self):
        self.log("Слой 6-7/9: кварталы и застройка")
        R = self.R
        rings = self.cfg["rings"]
        sectors = int(self.cfg["sectors"])
        for i in range(0, len(rings) - 1):
            r0, r1 = rings[i] * R, rings[i + 1] * R
            for j in range(sectors):
                a0 = 360.0 * j / sectors
                a1 = 360.0 * (j + 1) / sectors
                self.build_cell(r0, r1, a0, a1)

    def build_cell(self, r0, r1, a0, a1):
        d = self.district_at(0.5 * (a0 + a1))
        rm = 0.5 * (r0 + r1)
        radial_len = r1 - r0
        arc_len = math.radians(a1 - a0) * rm
        nu = int(clamp(round(radial_len / d["lot"] * self.rnd(0.82, 1.22)), 1, 40))
        nv = int(clamp(round(arc_len / d["lot"] * self.rnd(0.82, 1.22)), 1, 64))
        du, dv = radial_len / nu, (a1 - a0) / nv

        for iu in range(nu):
            for iv in range(nv):
                u = (iu + 0.5) / nu
                v = (iv + 0.5) / nv
                rr = lerp(r0, r1, u) + self.rnd(-0.05, 0.05) * du
                ang = lerp(a0, a1, v) + self.rnd(-0.05, 0.05) * dv
                cx, cy = polar(rr, ang)
                cx, cy = self.warp(cx, cy)

                w = du - d["gap"] + self.rnd(-100.0, 100.0)      # радиальный размер
                t = math.radians(dv) * rr - d["gap"] + self.rnd(-100.0, 100.0)  # тангенциальный
                if w < 900.0 or t < 900.0:
                    continue

                yaw = ang + 90.0 + self.rnd(-3.0, 3.0)
                cs, sn = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
                # AABB для проверки воды/зон, вписанный квадрат — для занятости
                ax = abs(w * 0.5 * cs) + abs(t * 0.5 * sn)
                ay = abs(w * 0.5 * sn) + abs(t * 0.5 * cs)
                ex = ey = min(w, t) * 0.5

                if self.water is not None and self.water.test(cx, cy, ax, ay):
                    continue
                if self.occ.test(cx, cy, ex, ey):
                    continue
                if self.in_zone(cx, cy, max(ax, ay) * 0.75):
                    continue
                if math.hypot(cx, cy) > self.R * (self.cfg["wall_radius"] - 0.020):
                    continue
                if self.chance((1.0 - d["dens"]) * 0.6):
                    continue

                self.occ.mark_rect(cx, cy, ex, ey)
                self.fill_block(cx, cy, w, t, yaw, d, rr)

    def fill_block(self, cx, cy, w, t, yaw, d, rr):
        """Периметральная застройка квартала: корпуса по 4 сторонам + двор."""
        detail = int(self.cfg["block_detail"])
        k = lerp(1.30, 0.78, clamp(rr / self.R, 0.0, 1.0))
        cs, sn = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))

        if detail == 0 or min(w, t) < 2600.0:
            self.building(cx, cy, w * 0.94, t * 0.94, yaw, d, k)
            return

        dep = clamp(min(w, t) * 0.32, 900.0, 1600.0)
        inner_t = t - 2.0 * dep
        inner_w = w - 2.0 * dep

        # корпуса вдоль радиальных (длинных) сторон
        segs = max(2, int(round(w / 850.0)))
        sw = w / segs
        for side in (-1.0, 1.0):
            oy = side * (t * 0.5 - dep * 0.5)
            for i in range(segs):
                ox = -w * 0.5 + sw * (i + 0.5)
                px = cx + ox * cs - oy * sn
                py = cy + ox * sn + oy * cs
                self.building(px, py, sw - 50.0, dep * self.rnd(0.86, 1.0), yaw, d, k)

        # корпуса вдоль тангенциальных (коротких) сторон
        if inner_t > 900.0:
            segs2 = max(2, int(round(inner_t / 850.0)))
            sd = inner_t / segs2
            for side in (-1.0, 1.0):
                ox = side * (w * 0.5 - dep * 0.5)
                for i in range(segs2):
                    oy = -inner_t * 0.5 + sd * (i + 0.5)
                    px = cx + ox * cs - oy * sn
                    py = cy + ox * sn + oy * cs
                    self.building(px, py, dep * self.rnd(0.86, 1.0), sd - 50.0, yaw, d, k)

        # двор
        if detail >= 2 and inner_w > 1100.0 and inner_t > 1100.0:
            if self.chance(0.75):
                self.plane("park", cx, cy, 22.0, inner_w, inner_t, yaw)
                for i in range(self.rng.randint(1, 3)):
                    self.tree(cx + self.rnd(-inner_w * 0.30, inner_w * 0.30),
                              cy + self.rnd(-inner_t * 0.30, inner_t * 0.30),
                              self.rnd(0.6, 0.9))
            else:
                self.plane("plaza", cx, cy, 22.0, inner_w, inner_t, yaw)

    def building(self, px, py, w, t, yaw, d, k):
        bh = self.rnd(d["hmin"], d["hmax"]) * k
        roll = self.rng.random()
        if roll > 0.972:
            bh *= 1.8
        elif roll > 0.992:
            bh *= 2.4
        self.box("b_" + d["name"], px, py, 0.0, w, t, bh, yaw)
        self.box("r_" + d["name"], px, py, bh, w * 0.985, t * 0.985, self.rnd(90.0, 190.0), yaw)
        self.bump("buildings")
        if bh > 3000.0 and self.chance(0.30):
            self.cone("roof_a", px, py, bh + 120.0, min(w, t) * 0.5, bh * 0.35)

    # ---------------------------------------------------------------- trees
    def tree(self, x, y, scale=1.0):
        h = 700.0 * scale
        self.cyl("tree", x, y, 0.0, 110.0 * scale, h * 0.45)
        self.sphere("tree", x, y, h * 0.35, 620.0 * scale)

    def build_trees(self):
        if not self.cfg["build_trees"]:
            return
        self.log("Слой 8/9: скверы и деревья")
        R = self.R
        sectors = int(self.cfg["sectors"])
        rings = self.cfg["rings"]
        for i in range(1, len(rings) - 1):
            for j in range(sectors):
                for _ in range(2):
                    rr = self.rnd(rings[i], rings[i + 1]) * R
                    ang = self.rnd(360.0 * j / sectors, 360.0 * (j + 1) / sectors)
                    cx, cy = polar(rr, ang)
                    if self.in_zone(cx, cy, 2000.0) or math.hypot(cx, cy) > R * 0.94:
                        continue
                    lw = 4600.0
                    if self.occ.test(cx, cy, lw, lw):
                        continue
                    self.occ.mark_rect(cx, cy, lw, lw)
                    self.cyl("park", cx, cy, 0.0, lw * 1.4, 45.0)
                    for _t in range(self.rng.randint(3, 6)):
                        self.tree(cx + self.rnd(-lw * 0.5, lw * 0.5),
                                  cy + self.rnd(-lw * 0.5, lw * 0.5), self.rnd(0.7, 1.1))

        # аллея вдоль стены
        for k in range(300):
            a = self.rnd(0.0, 360.0)
            p = polar(self.R * self.rnd(0.885, 0.945), a)
            if not self.water.test(p[0], p[1], 1400.0, 1400.0):
                self.tree(p[0], p[1], self.rnd(0.9, 1.3))

    # ---------------------------------------------------------------- build
    def build(self):
        if unreal is None:
            raise RuntimeError("Скрипт нужно запускать внутри Unreal Editor (py ...)")

        self.log("=" * 64)
        self.log("CITY GENERATOR v%s · seed=%s · R=%.0f м · секторов=%d · detail=%d" %
                 (VERSION, self.cfg["seed"], self.R / 100.0, self.cfg["sectors"],
                  self.cfg["block_detail"]))
        self.log("=" * 64)

        removed = self.clear()
        if removed:
            self.log("Удалено предыдущих объектов: %d" % removed)

        self.kit = {}
        self.bridges = []
        self.stats = {}
        self.zones = self.make_zones()
        self.spawn()

        self.occ = Mask(self.R * 1.25, 600.0)
        self.water = Mask(self.R * 1.25, 380.0) if self.cfg["build_water"] else None

        self.log("Слой 0/9: подложка города")
        self.cyl("ground", 0.0, 0.0, -140.0, self.R * 2.02, 150.0)

        self.rivers = self.make_rivers()
        if self.water is not None:
            for rv in self.rivers:
                for k in range(1, len(rv["pts"])):
                    self.water.mark_segment(rv["pts"][k - 1], rv["pts"][k],
                                            rv["width"] * 0.5 + 700.0, 400.0)
        self.build_water()
        self.build_landmarks()
        self.build_roads()
        self.build_bridges()
        self.build_wall()
        self.build_blocks()
        self.build_trees()

        total = sum(v for k, v in self.stats.items() if k != "instances")
        self.log("-" * 64)
        self.log("ГОТОВО · инстансов: %d · зданий: %d" % (total, self.stats.get("buildings", 0)))
        for key in sorted(self.stats):
            if key in ("instances", "buildings"):
                continue
            self.log("   %-16s %6d" % (key, self.stats[key]))
        self.log("Дальше: вид сверху (Alt+G), замена примитивов на меши (README §4).")
        return self.stats


# =============================================================================
#  ПРЕСЕТЫ
# =============================================================================
PRESETS = {
    "capital": dict(radius=160000.0, sectors=18, seed=1337),
    "fortress": dict(radius=90000.0, sectors=12, street_gap=520.0,
                     rings=[0.05, 0.16, 0.30, 0.48, 0.66, 0.82, 0.95],
                     wall_height=2800.0, wall_thickness=2200.0),
    "port": dict(radius=120000.0, sectors=16, seed=7),
    "huge": dict(radius=260000.0, sectors=24, street_gap=800.0),
}


def run(seed=None, preset=None, **kwargs):
    cfg = {}
    if preset:
        cfg.update(PRESETS.get(preset, {}))
    if seed is not None:
        cfg["seed"] = seed
    cfg.update(kwargs)
    builder = CityBuilder(cfg)
    return builder.build()


def clear(tag="CityGen"):
    b = CityBuilder({"tag": tag, "verbose": False})
    n = b.clear()
    if unreal:
        unreal.log("[CityGen] Удалено объектов: %d" % n)
    return n


# =============================================================================
#  ЗАПУСК:  py "city_generator.py"  [seed]
# =============================================================================
AUTO_RUN = True

if __name__ == "__main__" or AUTO_RUN:
    if unreal is not None:
        try:
            import sys
            _argv = [a for a in getattr(sys, "argv", []) if not a.startswith("-")]
            _seed = None
            for _a in _argv:
                if _a.strip().isdigit():
                    _seed = int(_a)
            run(seed=_seed)
        except Exception as _e:
            unreal.log_error("[CityGen] Ошибка: %s" % _e)
            import traceback
            unreal.log_error(traceback.format_exc())
