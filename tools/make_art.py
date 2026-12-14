#!/usr/bin/env python3
"""Generates the plugin artwork as SVG (woodblock-print style, ukiyo-e inspired).

    python3 make_art.py <outdir>      -> light.svg, dark.svg, mask.svg
Render with render_art.js afterwards.
"""
import math
import random
import sys
from pathlib import Path

W, H = 1280, 960
BASE = 628  # flat cloud base (hidden by a mist band)

PALETTES = {
    "light": dict(
        paper="#ecdfc3", sky_top="#1d3557", sky_mid="#3f6487", sky_glow="#f1e3c2",
        ink="#2b2522", cloud=["#fdfaf2", "#f7f2e5", "#ebe6da", "#8fa3b8"],
        mist="#e7c9a1", mist_edge="#b99772",
        far=["#2f4c70", "#7f9cb3"], snow="#f8f4ea", lake="#a9c0c8", lake_line="#4b6f8a",
        hill=["#8a9a5f", "#5f7143"], hill2=["#b4a46a", "#8a7d4b"],
        pine="#2f4a33", pine_dark="#1f3324", trunk="#5a3d2b",
        cart="#efe1a9", seal="#b8352a", rain=None, birds="#2b2522",
    ),
    "dark": dict(
        paper="#3a3a3f", sky_top="#0d1017", sky_mid="#22262f", sky_glow="#4a4b52",
        ink="#0c0c0f", cloud=["#6d717a", "#585c65", "#474a52", "#1b1d22"],
        mist="#5b5850", mist_edge="#2f2d29",
        far=["#151b25", "#38414f"], snow="#8d9097", lake="#3a434d", lake_line="#1b2430",
        hill=["#3c4334", "#262b20"], hill2=["#4a463a", "#302d24"],
        pine="#1a231b", pine_dark="#0f150f", trunk="#2a2019",
        cart="#8a8364", seal="#6e2a24", rain="#c9d2de", birds=None,
    ),
}


CX0, CX1 = 70.0, 1215.0


def top(x):
    """upper envelope of the cloud"""
    t = (x - CX0) / (CX1 - CX0)
    tower = math.exp(-((t - 0.56) / 0.2) ** 2)
    shoulder = math.exp(-((t - 0.26) / 0.16) ** 2)
    body = math.sin(math.pi * max(0.0, min(1.0, t))) ** 0.55
    return BASE - 175 * body - 345 * tower - 150 * shoulder


def cloud_lobes(seed=11):
    """Organic cumulus: circles scattered inside an asymmetric towering envelope.
    Returned back-to-front (top first)."""
    rnd = random.Random(seed)
    x0, x1 = CX0, CX1

    lobes = []
    tries = 0
    while tries < 30000 and len(lobes) < 80:
        tries += 1
        x = rnd.uniform(x0 + 30, x1 - 30)
        t = (x - x0) / (x1 - x0)
        r = rnd.uniform(44, 118) * (0.55 + 0.45 * math.sin(math.pi * t) ** 0.6)
        ty = top(x)
        y = rnd.uniform(ty + r * 0.75, BASE + r * 0.3)
        if y - r < ty - r * 0.25 or y > BASE + r * 0.45:
            continue
        if any(math.hypot(x - a, y - b) < 0.66 * (r + c) for a, b, c, _ in lobes):
            continue
        lobes.append((x, y, r, 0))
    lobes.sort(key=lambda l: l[1] - 0.15 * l[2])
    return lobes




def defs(p, dark):
    c = p["cloud"]
    return f"""
<defs>
  <linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="{p['sky_top']}"/>
    <stop offset="0.16" stop-color="{p['sky_mid']}"/>
    <stop offset="0.42" stop-color="{p['sky_glow']}" stop-opacity="{1 if dark else 0.0}"/>
    <stop offset="1" stop-color="{p['sky_glow']}" stop-opacity="{1 if dark else 0.0}"/>
  </linearGradient>
  <linearGradient id="lobe" x1="0" y1="0" x2="0.1" y2="1">
    <stop offset="0" stop-color="{c[0]}"/>
    <stop offset="0.6" stop-color="{c[1]}"/>
    <stop offset="1" stop-color="{c[2]}"/>
  </linearGradient>
  <linearGradient id="cshade" x1="0" y1="0" x2="0" y2="{BASE}" gradientUnits="userSpaceOnUse">
    <stop offset="0" stop-color="{c[3]}" stop-opacity="0"/>
    <stop offset="0.5" stop-color="{c[3]}" stop-opacity="0"/>
    <stop offset="1" stop-color="{c[3]}" stop-opacity="{0.6 if dark else 0.38}"/>
  </linearGradient>
  <linearGradient id="far" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="{p['far'][0]}"/>
    <stop offset="1" stop-color="{p['far'][1]}"/>
  </linearGradient>
  <linearGradient id="hill" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="{p['hill'][0]}"/>
    <stop offset="1" stop-color="{p['hill'][1]}"/>
  </linearGradient>
  <linearGradient id="hill2" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="{p['hill2'][0]}"/>
    <stop offset="1" stop-color="{p['hill2'][1]}"/>
  </linearGradient>
  <linearGradient id="lake" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="{p['lake']}"/>
    <stop offset="1" stop-color="{p['lake_line']}" stop-opacity="0.55"/>
  </linearGradient>
  <radialGradient id="vignette" cx="0.5" cy="0.48" r="0.75">
    <stop offset="0.6" stop-color="#000" stop-opacity="0"/>
    <stop offset="1" stop-color="#2a1a08" stop-opacity="{0.55 if dark else 0.28}"/>
  </radialGradient>
  <!-- woodblock paper: fibres + grain -->
  <filter id="paper" x="0" y="0" width="100%" height="100%">
    <feTurbulence type="fractalNoise" baseFrequency="0.006 0.9" numOctaves="2" seed="3" result="fib"/>
    <feColorMatrix in="fib" type="matrix" values="0 0 0 0 0.35  0 0 0 0 0.27  0 0 0 0 0.15  0 0 0 -1.2 0.62" result="fibA"/>
    <feTurbulence type="fractalNoise" baseFrequency="0.9" numOctaves="2" seed="9" result="grain"/>
    <feColorMatrix in="grain" type="matrix" values="0 0 0 0 0.3  0 0 0 0 0.24  0 0 0 0 0.16  0 0 0 -1.4 0.8" result="grainA"/>
    <feMerge><feMergeNode in="fibA"/><feMergeNode in="grainA"/></feMerge>
  </filter>
  <!-- slightly uneven, hand-cut ink lines -->
  <filter id="inkrough" x="-5%" y="-5%" width="110%" height="110%">
    <feTurbulence type="fractalNoise" baseFrequency="0.045" numOctaves="2" seed="4" result="n"/>
    <feDisplacementMap in="SourceGraphic" in2="n" scale="3.2" xChannelSelector="R" yChannelSelector="G"/>
  </filter>
  <!-- woodblock pigment mottling for flat colour areas -->
  <filter id="mottle" x="0" y="0" width="100%" height="100%">
    <feTurbulence type="fractalNoise" baseFrequency="0.018" numOctaves="4" seed="11" result="m"/>
    <feColorMatrix in="m" type="matrix" values="0 0 0 0 0.12  0 0 0 0 0.16  0 0 0 0 0.22  0 0 0 -0.35 0.16"/>
  </filter>
  <clipPath id="frame"><rect x="0" y="0" width="{W}" height="{H}"/></clipPath>
</defs>"""


def arc_path(x, y, r, a0, a1):
    p0 = (x + r * math.cos(math.radians(a0)), y + r * math.sin(math.radians(a0)))
    p1 = (x + r * math.cos(math.radians(a1)), y + r * math.sin(math.radians(a1)))
    return f"M{p0[0]:.1f},{p0[1]:.1f} A{r:.1f},{r:.1f} 0 0 1 {p1[0]:.1f},{p1[1]:.1f}"


def cloud_svg(p, lobes, dark, mask=False):
    ink = p["ink"]
    clip = f'<clipPath id="cbase"><rect x="0" y="0" width="{W}" height="{BASE}"/></clipPath>'
    if mask:
        return clip + '<g clip-path="url(#cbase)">' + "".join(
            f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r + 4:.1f}" fill="#000"/>' for x, y, r, _ in lobes) + "</g>"
    rnd = random.Random(3)
    o = [clip, '<g clip-path="url(#cbase)">']
    # 1) outline under everything -> clean outer contour
    o.append(f'<g filter="url(#inkrough)" fill="{ink}" stroke="{ink}" stroke-width="11">')
    o += [f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}"/>' for x, y, r, _ in lobes]
    o.append("</g>")
    env = " L".join(f"{x:.0f},{top(x) + 85:.0f}" for x in range(int(CX0) + 90, int(CX1) - 89, 10))
    o.append(f'<path d="M{CX0 + 90:.0f},{BASE} L{env} L{CX1 - 90:.0f},{BASE}Z" fill="{p["cloud"][1]}"/>')
    # 2) back-to-front: each lobe filled with its own soft bokashi, then the
    #    visible upper arc where it overlaps the lobes behind it
    o.append('<g filter="url(#inkrough)">')
    for i, (x, y, r, _) in enumerate(lobes):
        o.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="url(#lobe)"/>')
        if i > 2 and rnd.random() < 0.72:
            a0 = rnd.uniform(188, 212); a1 = rnd.uniform(328, 352)
            o.append(f'<path d="{arc_path(x, y, r, a0, a1)}" fill="none" stroke="{ink}" '
                     f'stroke-width="4.4" stroke-linecap="round"/>')
            if rnd.random() < 0.3:  # engraved double line
                o.append(f'<path d="{arc_path(x, y + 1, r - 9, a0 + 14, a1 - 14)}" fill="none" stroke="{ink}" '
                         f'stroke-width="1.6" stroke-linecap="round" opacity="0.55"/>')
    o.append("</g>")
    # 3) overall shading: the cloud darkens towards its base
    o.append('<clipPath id="cunion">' + "".join(
        f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r - 3:.1f}"/>' for x, y, r, _ in lobes) + "</clipPath>")
    o.append(f'<rect x="0" y="0" width="{W}" height="{BASE}" fill="url(#cshade)" clip-path="url(#cunion)"/>')
    o.append("</g>")
    return "\n".join(o)


def mist_band(x0, x1, y, h, p, opacity=0.9, step=True):
    """Kasumi: flat mist band, faded at both ends (bokashi), with a stepped top."""
    r = h / 2
    s = h * 0.45 if step else 0
    mid = x0 + (x1 - x0) * 0.42
    d = (f"M{x0 + r},{y + s} H{mid} L{mid + s},{y} H{x1 - r} A{r},{r} 0 0 1 {x1 - r},{y + h} "
         f"H{x0 + r} A{(h - s) / 2},{(h - s) / 2} 0 0 1 {x0 + r},{y + s}Z")
    gid = f"mist{int(x0)}_{int(y)}"
    return (f'<linearGradient id="{gid}" x1="0" y1="0" x2="1" y2="0">'
            f'<stop offset="0" stop-color="{p["mist"]}" stop-opacity="0"/>'
            f'<stop offset="0.14" stop-color="{p["mist"]}" stop-opacity="{opacity}"/>'
            f'<stop offset="0.86" stop-color="{p["mist"]}" stop-opacity="{opacity}"/>'
            f'<stop offset="1" stop-color="{p["mist"]}" stop-opacity="0"/></linearGradient>'
            f'<path d="{d}" fill="url(#{gid})" stroke="{p["mist_edge"]}" stroke-opacity="0.35" '
            f'stroke-width="1.6" filter="url(#inkrough)"/>')


def pine(x, y, s, p, lean=1):
    """Stylised pine: bent trunk + flat layered foliage pads."""
    ink = p["ink"]
    parts = [f'<path d="M{x},{y} C{x + 10 * lean * s},{y - 60 * s} {x - 18 * lean * s},{y - 110 * s} {x + 14 * lean * s},{y - 170 * s}" '
             f'fill="none" stroke="{p["trunk"]}" stroke-width="{9 * s:.1f}" stroke-linecap="round"/>']
    pads = [(-4, -175, 62, 18), (22, -140, 48, 14), (-26, -118, 44, 13), (10, -92, 40, 12), (-14, -205, 40, 13)]
    for dx, dy, rw, rh in pads:
        cx, cy = x + dx * s * lean, y + dy * s
        rw, rh = rw * s, rh * s
        # scalloped pad
        bumps = 5
        d = f"M{cx - rw:.1f},{cy:.1f} "
        for b in range(bumps):
            bx0 = cx - rw + (2 * rw) * b / bumps
            bx1 = cx - rw + (2 * rw) * (b + 1) / bumps
            d += f"Q{(bx0 + bx1) / 2:.1f},{cy - rh * 1.9:.1f} {bx1:.1f},{cy:.1f} "
        d += f"Q{cx:.1f},{cy + rh * 1.1:.1f} {cx - rw:.1f},{cy:.1f}Z"
        parts.append(f'<path d="{d}" fill="{p["pine"]}" stroke="{ink}" stroke-width="2.2"/>')
        for k in range(1, 4):
            parts.append(f'<line x1="{cx - rw * 0.7:.1f}" y1="{cy - rh * 0.35 * k:.1f}" x2="{cx + rw * 0.7:.1f}" '
                         f'y2="{cy - rh * 0.35 * k:.1f}" stroke="{p["pine_dark"]}" stroke-width="1.4"/>')
    return f'<g filter="url(#inkrough)">{"".join(parts)}</g>'


def landscape(p, dark):
    ink = p["ink"]
    o = []
    # distant volcano + range
    o.append(f'<path d="M-20,790 L-20,787 C60,780 120,767 170,753 C230,733 290,685 330,657 '
             f'C342,649 352,649 364,657 C410,691 470,735 540,757 C600,773 640,761 700,767 '
             f'C760,773 800,751 860,757 C930,765 1000,745 1080,761 C1160,775 1220,763 1300,771 L1300,790Z" '
             f'fill="url(#far)" stroke="{ink}" stroke-width="3.5" filter="url(#inkrough)"/>')
    # snow cap with jagged lower edge
    o.append(f'<path d="M298,681 C312,669 322,660 330,657 C342,649 352,649 364,657 C376,665 388,675 400,685 '
             f'L388,695 L378,686 L366,703 L355,689 L344,707 L333,691 L320,705 L311,691 Z" '
             f'fill="{p["snow"]}" stroke="{ink}" stroke-width="2.6" filter="url(#inkrough)"/>')
    # lake
    o.append(f'<rect x="-10" y="770" width="1300" height="70" fill="url(#lake)"/>')
    o.append(f'<g stroke="{p["lake_line"]}" stroke-width="2" fill="none" opacity="0.8">')
    rnd = random.Random(5)
    for row in range(5):
        yy = 782 + row * 12
        x = rnd.uniform(-40, 0)
        while x < 1300:
            w = rnd.uniform(30, 60)
            o.append(f'<path d="M{x:.0f},{yy} q{w / 2:.0f},-6 {w:.0f},0"/>')
            x += w + rnd.uniform(18, 50)
    o.append("</g>")
    # mid hills
    o.append(f'<path d="M-20,960 L-20,812 C80,790 180,800 260,818 C340,836 420,826 520,840 '
             f'C600,850 660,880 720,960Z" fill="url(#hill2)" stroke="{ink}" stroke-width="3.5" filter="url(#inkrough)"/>')
    o.append(f'<path d="M560,960 C640,900 760,848 880,830 C980,816 1080,790 1180,786 C1240,784 1280,790 1300,794 '
             f'L1300,960Z" fill="url(#hill)" stroke="{ink}" stroke-width="3.5" filter="url(#inkrough)"/>')
    # foreground ridge left
    o.append(f'<path d="M-20,960 L-20,880 C60,866 150,872 230,896 C300,918 360,936 420,960Z" '
             f'fill="url(#hill)" stroke="{ink}" stroke-width="3.5" filter="url(#inkrough)"/>')
    # tiny grass strokes on hills
    o.append(f'<g stroke="{ink}" stroke-width="1.6" opacity="0.45">')
    for _ in range(70):
        x = rnd.uniform(700, 1280); y = rnd.uniform(850, 950)
        if y > 0.0:
            o.append(f'<line x1="{x:.0f}" y1="{y:.0f}" x2="{x + rnd.uniform(-3, 3):.0f}" y2="{y - rnd.uniform(5, 10):.0f}"/>')
    for _ in range(30):
        x = rnd.uniform(0, 330); y = rnd.uniform(905, 955)
        o.append(f'<line x1="{x:.0f}" y1="{y:.0f}" x2="{x + rnd.uniform(-3, 3):.0f}" y2="{y - rnd.uniform(5, 10):.0f}"/>')
    o.append("</g>")
    # pines on the right hill
    o.append(pine(1000, 842, 0.9, p, 1))
    o.append(pine(1085, 822, 1.05, p, -1))
    o.append(pine(1180, 812, 0.85, p, 1))
    o.append(pine(120, 900, 0.75, p, -1))
    return "\n".join(o)


def rain(p):
    rnd = random.Random(42)
    o = [f'<g stroke="{p["rain"]}" stroke-linecap="round">']
    for _ in range(520):
        x = rnd.uniform(-100, W + 50)
        y = rnd.uniform(380, H)
        ln = rnd.uniform(40, 110)
        o.append(f'<line x1="{x:.1f}" y1="{y:.1f}" x2="{x - ln * 0.22:.1f}" y2="{y + ln:.1f}" '
                 f'stroke-width="{rnd.uniform(0.8, 1.7):.1f}" opacity="{rnd.uniform(0.12, 0.32):.2f}"/>')
    o.append("</g>")
    return "\n".join(o)


def birds(p):
    o = [f'<g fill="none" stroke="{p["birds"]}" stroke-width="2.6" stroke-linecap="round">']
    for x, y, s in [(1110, 250, 1.0), (1150, 228, 0.8), (1180, 262, 0.7), (1205, 240, 0.6)]:
        o.append(f'<path d="M{x - 14 * s},{y - 4 * s} q{7 * s},-6 {14 * s},4 q{7 * s},-10 {14 * s},-4"/>')
    o.append("</g>")
    return "\n".join(o)


def cartouche(p, dark):
    ink = p["ink"]
    txt = "#2b2522" if not dark else "#1c1b18"
    return f"""
<g filter="url(#inkrough)">
  <rect x="44" y="46" width="78" height="250" fill="{p['cart']}" stroke="{ink}" stroke-width="3"/>
  <rect x="51" y="53" width="64" height="236" fill="none" stroke="{ink}" stroke-width="1.4"/>
</g>
<text x="83" y="74" font-family="Noto Serif CJK JP" font-weight="700" font-size="46" fill="{txt}"
      writing-mode="vertical-rl" letter-spacing="6" text-anchor="start">雲の響</text>
<g transform="translate(64,312)">
  <rect width="38" height="38" fill="{p['seal']}" rx="3"/>
  <text x="19" y="29" font-family="Noto Serif CJK JP" font-weight="700" font-size="28" fill="{p['cart']}" text-anchor="middle">響</text>
</g>"""


def build(kind):
    p = PALETTES["dark" if kind == "dark" else "light"]
    dark = kind == "dark"
    lobes = cloud_lobes()
    if kind == "mask":
        return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">'
                f'{cloud_svg(p, lobes, dark, mask=True)}</svg>')

    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">',
             defs(p, dark),
             f'<g clip-path="url(#frame)">',
             f'<rect width="{W}" height="{H}" fill="{p["paper"]}"/>',
             f'<rect width="{W}" height="{H}" fill="url(#sky)"/>',
             f'<rect width="{W}" height="{H}" filter="url(#mottle)"/>']
    if not dark:
        parts.append(birds(p))
    parts.append(landscape(p, dark))
    # cloud, its base dissolving in a mist band; one more band over the lake
    parts.append(cloud_svg(p, lobes, dark))
    parts.append(mist_band(-120, 1400, 606, 44, p, 0.97))
    if dark:
        parts.append(rain(p))
    parts.append(cartouche(p, dark))
    parts.append(f'<rect width="{W}" height="{H}" filter="url(#paper)" opacity="{0.55 if not dark else 0.35}"/>')
    parts.append(f'<rect width="{W}" height="{H}" fill="url(#vignette)"/>')
    parts.append(f'<rect x="5" y="5" width="{W - 10}" height="{H - 10}" fill="none" stroke="{p["ink"]}" stroke-width="5"/>')
    parts.append("</g></svg>")
    return "\n".join(parts)


if __name__ == "__main__":
    out = Path(sys.argv[1] if len(sys.argv) > 1 else ".")
    out.mkdir(parents=True, exist_ok=True)
    for k in ("light", "dark", "mask"):
        (out / f"{k}.svg").write_text(build(k), encoding="utf-8")
    print("written to", out)
