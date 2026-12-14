# Produces the placeholder enemy sprites and the three newer enemy data files.
# Run from the project root: python3 tools/make_enemy_assets.py
import math, os, re

W, H = 44, 30
AX, AY = 16, 30
OUT = "assets/test_enemy/enemies"

ENEMIES = {
  "knight":   dict(base=(190, 70, 60),  accent=(240, 200, 70),  weapon="sword",  crest="plume",  shield=False),
  "berserker":dict(base=(220, 120, 40), accent=(150, 40, 30),   weapon="axe",    crest="horns",  shield=False),
  "warden":   dict(base=(70, 110, 190), accent=(220, 220, 90),  weapon="mace",   crest="tall",   shield=True),
  "assassin": dict(base=(110, 60, 160), accent=(200, 60, 90),   weapon="dagger", crest="hood",   shield=False),
  "brute":    dict(base=(80, 130, 70),  accent=(200, 170, 90),  weapon="hammer", crest="bald",   shield=False),
  "duelist":  dict(base=(60, 170, 170), accent=(240, 240, 240), weapon="rapier", crest="feather", shield=False),
}

POSES = {
  "idle0":    dict(lean=0,  bob=0,  legs="stand", ang=65,  hand=(9, 17)),
  "idle1":    dict(lean=0,  bob=1,  legs="stand", ang=70,  hand=(9, 18)),
  "walk0":    dict(lean=1,  bob=0,  legs="walk0", ang=60,  hand=(9, 17)),
  "walk1":    dict(lean=1,  bob=0,  legs="walk1", ang=60,  hand=(9, 17)),
  "jump":     dict(lean=1,  bob=-1, legs="jump",  ang=30,  hand=(10, 15)),
  "windup":   dict(lean=-2, bob=0,  legs="stand", ang=-125, hand=(5, 9)),
  "attack":   dict(lean=3,  bob=1,  legs="walk0", ang=0,   hand=(11, 15)),
  "recovery": dict(lean=2,  bob=2,  legs="stand", ang=50,  hand=(10, 19)),
  "hurt":     dict(lean=-3, bob=0,  legs="stand", ang=100, hand=(6, 17), flash=True),
  "stunned0": dict(lean=0,  bob=2,  legs="stand", ang=85,  hand=(8, 19), stars=0, headdown=True),
  "stunned1": dict(lean=0,  bob=2,  legs="stand", ang=85,  hand=(8, 19), stars=1, headdown=True),
  "dead":     dict(dead=True),
}

ANIMS = [
  ("idle", ["idle0", "idle1"], 2, True),
  ("walk", ["walk0", "walk1"], 6, True),
  ("jump", ["jump"], 1, False),
  ("windup", ["idle0", "windup"], 1, False),
  ("attack", ["attack"], 1, False),
  ("recovery", ["recovery"], 1, False),
  ("hurt", ["hurt"], 1, False),
  ("stunned", ["stunned0", "stunned1"], 4, True),
  ("dead", ["dead"], 1, False),
]

class Canvas:
  def __init__(self):
    self.g = [["." for _ in range(W)] for _ in range(H)]
  def put(self, x, y, c):
    x, y = int(x), int(y)
    if 0 <= x < W and 0 <= y < H:
      self.g[y][x] = c
  def rect(self, x0, y0, x1, y1, c):
    for y in range(int(y0), int(y1) + 1):
      for x in range(int(x0), int(x1) + 1):
        self.put(x, y, c)
  def line(self, x0, y0, x1, y1, c, thick=1):
    n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
    for i in range(n + 1):
      t = i / max(n, 1)
      x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
      for dx in range(thick):
        for dy in range(thick):
          self.put(round(x) + dx, round(y) + dy, c)
  def rows(self):
    return ["".join(r) for r in self.g]

def weapon(cv, kind, hx, hy, ang):
  dx, dy = math.cos(math.radians(ang)), math.sin(math.radians(ang))
  nx, ny = -dy, dx
  def at(d):
    return hx + dx * d, hy + dy * d
  if kind == "sword":
    cv.line(hx, hy, *at(3), "w")
    gx, gy = at(3)
    cv.line(gx - nx * 2, gy - ny * 2, gx + nx * 2, gy + ny * 2, "a")
    cv.line(*at(4), *at(16), "s")
  elif kind == "axe":
    cv.line(hx, hy, *at(12), "w")
    ex, ey = at(11)
    cv.rect(ex - 2, ey - 2, ex + 2, ey + 2, "s")
    cv.rect(ex - 1, ey - 1, ex + 1, ey + 1, "a")
  elif kind == "mace":
    cv.line(hx, hy, *at(10), "w")
    ex, ey = at(11)
    cv.rect(ex - 2, ey - 2, ex + 2, ey + 2, "s")
    cv.put(ex, ey, "a")
  elif kind == "dagger":
    cv.line(hx, hy, *at(2), "w")
    cv.line(*at(3), *at(9), "s")
  elif kind == "hammer":
    cv.line(hx, hy, *at(15), "w")
    ex, ey = at(15)
    cv.rect(ex - 3, ey - 3, ex + 3, ey + 2, "s")
    cv.rect(ex - 2, ey - 2, ex + 2, ey - 1, "a")
  elif kind == "rapier":
    cv.line(hx, hy, *at(3), "w")
    gx, gy = at(3)
    cv.line(gx - nx * 2, gy - ny * 2, gx + nx * 2, gy + ny * 2, "a")
    cv.line(*at(4), *at(21), "s")

def draw(spec, pose):
  cv = Canvas()
  if pose.get("dead"):
    cv.rect(6, 25, 25, 29, "b")
    cv.rect(6, 28, 25, 29, "d")
    cv.rect(26, 24, 32, 29, "d")
    cv.rect(29, 26, 32, 27, "k")
    cv.rect(2, 26, 6, 29, "d")
    cv.line(8, 22, 20, 22, "s")
    cv.put(8, 22, "w")
    return cv.rows()
  lean, bob = pose["lean"], pose["bob"]
  legs = pose["legs"]
  top = 11 + bob
  # legs
  if legs == "stand":
    L = [(-5, 21, 29, 0), (1, 21, 29, 0)]
  elif legs == "walk0":
    L = [(-7, 21, 29, -1), (3, 21, 27, 1)]
  elif legs == "walk1":
    L = [(-3, 21, 27, -1), (1, 21, 29, 1)]
  else:
    L = [(-6, 21, 25, 0), (2, 21, 24, 1)]
  for x, y0, y1, shift in L:
    cv.rect(AX + x, y0, AX + x + 3, y1, "d")
    cv.rect(AX + x + shift, y1 - 1, AX + x + 4 + shift, y1, "k")
  brute = spec["crest"] == "bald"
  half = 8 if brute else 6
  # back arm
  cv.line(AX - 3 + lean, top + 2, AX - 6 + lean, top + 8, "d", 2)
  if spec["weapon"] == "dagger":
    cv.line(AX - 6 + lean, top + 9, AX - 8 + lean, top + 14, "s")
  # torso
  cv.rect(AX - half + lean, top, AX + half + lean, 21 + bob, "b")
  cv.rect(AX - half + lean, 19 + bob, AX + half + lean, 20 + bob, "d")
  cv.rect(AX - half + lean, top, AX + half + lean, top + 1, "l")
  if pose.get("flash"):
    cv.rect(AX - half + lean, top + 2, AX + half + lean, 18 + bob, "l")
  # head
  hy = 3 + bob + (2 if pose.get("headdown") else 0)
  hx = AX + lean
  crest = spec["crest"]
  cv.rect(hx - 4, hy, hx + 4, hy + 7, "d")
  cv.rect(hx, hy + 3, hx + 5, hy + 4, "k")
  if crest == "plume":
    cv.rect(hx - 2, hy - 3, hx, hy - 1, "a")
    cv.rect(hx - 4, hy - 1, hx - 3, hy, "a")
  elif crest == "horns":
    cv.line(hx - 4, hy, hx - 6, hy - 3, "s")
    cv.line(hx + 4, hy, hx + 6, hy - 3, "s")
  elif crest == "tall":
    cv.rect(hx - 3, hy - 3, hx + 3, hy - 1, "d")
    cv.rect(hx - 1, hy - 4, hx + 1, hy - 4, "a")
  elif crest == "hood":
    cv.rect(hx - 5, hy + 1, hx - 5, hy + 7, "d")
    cv.rect(hx - 3, hy - 2, hx + 2, hy - 1, "d")
    cv.line(hx - 4, hy + 8, hx - 11, hy + 10, "a", 2)
  elif crest == "bald":
    cv.rect(hx - 4, hy + 6, hx + 4, hy + 7, "s")
  elif crest == "feather":
    cv.rect(hx - 5, hy - 1, hx + 5, hy, "d")
    cv.line(hx - 3, hy - 1, hx - 9, hy - 5, "a")
  # front arm and weapon
  hand = (AX + pose["hand"][0] + lean, pose["hand"][1] + bob)
  cv.line(AX + half - 3 + lean, top + 2, hand[0], hand[1], "l", 2)
  if pose.get("ang") is not None:
    weapon(cv, spec["weapon"], hand[0] + 1, hand[1] + 1, pose["ang"])
  if spec["shield"]:
    cv.rect(AX + half + lean - 1, top + 1, AX + half + 3 + lean, 20 + bob, "a")
    cv.rect(AX + half + lean, top + 2, AX + half + 2 + lean, 19 + bob, "l")
  if "stars" in pose:
    o = pose["stars"] * 3
    for sx in (-4 + o, 2 - o, 6):
      cv.put(hx + sx, hy - 3 - (sx % 2), "y")
  return cv.rows()

def shade(c, f):
  return tuple(max(0, min(255, int(v * f))) for v in c)

def sprite_text(name, spec):
  base = spec["base"]
  pal = {
    "b": base, "d": shade(base, 0.62), "l": shade(base, 1.3),
    "s": (190, 196, 208), "w": (120, 82, 50), "k": (24, 24, 34),
    "y": (255, 230, 90), "a": spec["accent"],
  }
  out = ["# Placeholder sprite of the %s, written by tools/make_enemy_assets.py (format: source/game/Sprite.h)." % name,
         "[sprite]", "scale = 3", "anchor = %d %d" % (AX, AY), "[palette]"]
  for k, v in pal.items():
    out.append("%s = %d %d %d" % (k, *v))
  for fname, pose in POSES.items():
    out.append("[frame %s]" % fname)
    for r in draw(spec, pose):
      out.append("row = " + r)
  for aname, frames, fps, loop in ANIMS:
    out += ["[animation %s]" % aname, "frames = " + " ".join(frames), "fps = %d" % fps, "loop = %s" % ("true" if loop else "false")]
  return "\n".join(out) + "\n"

ATTACKS = {
"assassin": ("Assassin", "110 60 160", "0:0.95 40:0.9 100:0.85", "0:0.7 40:0.4 100:0.1", """
[attack Stab]
windup = 0.22
active = 0.08
recovery = 0.32
damage = 7
knockback = 120
minRange = 0
maxRange = 100
weight = 4
family = jab
parryMultiplier = 1.5
staggerBlock = 6
staggerParry = 2
parryRecoil = 3
hitbox = 24 -6; 96 -4; 96 8; 24 10

[attack Twin Cut]
windup = 0.3
active = 0.2
recovery = 0.45
damage = 9
knockback = 170
minRange = 0
maxRange = 95
weight = 3
family = slash
parryMultiplier = 1.2
staggerBlock = 8
staggerParry = 3
parryRecoil = 4
hitbox = 20 -26; 80 -20; 80 24; 20 30

[attack Backstab Lunge]
windup = 0.4
active = 0.2
recovery = 0.55
damage = 11
knockback = 200
minRange = 70
maxRange = 260
weight = 2
family = thrust
advance = 190
parryMultiplier = 0.9
staggerBlock = 10
staggerParry = 3
parryRecoil = 5
hitbox = 26 -8; 100 0; 26 14

[attack Dash Slash]
windup = 0.35
active = 0.15
recovery = 0.5
damage = 10
knockback = 220
minRange = 100
maxRange = 300
weight = 2
family = thrust
advance = 240
parryMultiplier = 0.9
staggerBlock = 9
staggerParry = 3
parryRecoil = 5
hitbox = 26 -10; 90 -6; 90 12; 26 16

[attack Vault Strike]
windup = 0.4
active = 0.45
recovery = 0.7
damage = 13
knockback = 260
minRange = 80
maxRange = 260
weight = 2
family = aerial
leap = 560
advance = 140
parryMultiplier = 0
staggerBlock = 14
staggerParry = 0
parryRecoil = 0
hitbox = 0 6; 80 6; 80 56; 0 56
"""),
"brute": ("Brute", "80 130 70", "0:0.6 40:0.5 100:0.45", "0:0.8 40:0.5 100:0.15", """
[attack Hammer Smash]
windup = 1.0
active = 0.16
recovery = 1.1
damage = 30
knockback = 480
minRange = 20
maxRange = 100
weight = 3
family = heavy
parryMultiplier = 0.5
staggerBlock = 28
staggerParry = 6
parryRecoil = 10
hitbox = 26 -88; 80 -88; 84 48; 26 48

[attack Ground Pound]
windup = 0.9
active = 0.2
recovery = 1.0
damage = 20
knockback = 360
minRange = 0
maxRange = 170
weight = 2
family = shock
parryMultiplier = 0
staggerBlock = 18
staggerParry = 0
parryRecoil = 0
hitbox = 30 24; 160 24; 160 46; 30 46
hitbox = -30 24; -160 24; -160 46; -30 46

[attack Backhand]
windup = 0.55
active = 0.14
recovery = 0.7
damage = 14
knockback = 300
minRange = 0
maxRange = 110
weight = 2
family = slash
parryMultiplier = 0.9
staggerBlock = 14
staggerParry = 4
parryRecoil = 6
hitbox = 20 -20; 100 -16; 110 10; 20 30

[attack Charge]
windup = 0.7
active = 0.35
recovery = 0.9
damage = 18
knockback = 420
minRange = 100
maxRange = 320
weight = 2
family = thrust
advance = 260
parryMultiplier = 0
staggerBlock = 20
staggerParry = 0
parryRecoil = 0
hitbox = 24 -40; 70 -40; 70 40; 24 40

[attack Shoulder Bash]
windup = 0.45
active = 0.12
recovery = 0.6
damage = 8
knockback = 380
minRange = 0
maxRange = 70
weight = 2
family = bash
parryMultiplier = 0
staggerBlock = 20
staggerParry = 0
parryRecoil = 0
hitbox = 20 -30; 62 -30; 62 40; 20 40
"""),
"duelist": ("Duelist", "60 170 170", "0:0.7 40:0.55 100:0.4", "0:1.0 40:0.8 100:0.5", """
[attack Thrust]
windup = 0.3
active = 0.1
recovery = 0.45
damage = 10
knockback = 170
minRange = 30
maxRange = 140
weight = 3
family = thrust
parryMultiplier = 1.2
staggerBlock = 9
staggerParry = 3
parryRecoil = 5
hitbox = 26 -4; 120 0; 26 10

[attack Riposte Cut]
windup = 0.35
active = 0.12
recovery = 0.5
damage = 12
knockback = 220
minRange = 0
maxRange = 110
weight = 2
family = slash
parryMultiplier = 0.7
staggerBlock = 10
staggerParry = 3
parryRecoil = 7
hitbox = 24 -30; 84 -20; 90 12; 24 20

[attack Feint Slash]
windup = 0.7
active = 0.12
recovery = 0.6
damage = 13
knockback = 240
minRange = 0
maxRange = 110
weight = 2
family = slash
parryMultiplier = 1.0
staggerBlock = 12
staggerParry = 4
parryRecoil = 5
hitbox = 26 -14; 70 -16; 92 6; 70 28; 26 26; 42 6

[attack Lunge Thrust]
windup = 0.45
active = 0.2
recovery = 0.6
damage = 13
knockback = 260
minRange = 80
maxRange = 260
weight = 2
family = thrust
advance = 170
parryMultiplier = 0.8
staggerBlock = 12
staggerParry = 4
parryRecoil = 6
hitbox = 26 -8; 110 0; 26 14

[attack Fleche]
windup = 0.5
active = 0.45
recovery = 0.75
damage = 15
knockback = 280
minRange = 100
maxRange = 300
weight = 2
family = aerial
leap = 520
advance = 200
parryMultiplier = 0
staggerBlock = 16
staggerParry = 0
parryRecoil = 0
hitbox = 0 0; 100 0; 100 50; 0 50
"""),
}

def make_ini(name):
  title, color, a, c, attacks = ATTACKS[name]
  s = open(OUT + "/knight/enemy.ini").read()
  head = s[:s.index("[attack ")]
  head = re.sub(r"^name = .*$", "name = " + title, head, flags=re.M)
  head = re.sub(r"^color = .*$", "color = " + color, head, flags=re.M)
  head = re.sub(r"^aCurve = .*$", "aCurve = " + a, head, flags=re.M)
  head = re.sub(r"^cCurve = .*$", "cCurve = " + c, head, flags=re.M)
  return head + attacks.lstrip("\n")

for name, spec in ENEMIES.items():
  os.makedirs(OUT + "/" + name, exist_ok=True)
  if name in ATTACKS:
    open(OUT + "/" + name + "/enemy.ini", "w").write(make_ini(name))
  open(OUT + "/" + name + "/sprite.spr", "w").write(sprite_text(name, spec))
print("done")
