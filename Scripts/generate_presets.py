import pathlib
import sys
import xml.etree.ElementTree as ElementTree

OUTPUT = pathlib.Path(__file__).resolve().parent.parent / "Presets"
SHAPES = ["Sine", "Triangle", "Saw", "Square", "Steps", "Bezier", "Logistic", "Lorenz"]
DIVISIONS = ["1/4", "1/8", "1/8d", "1/8t", "1/16", "1/16d", "1/16t", "1/16q", "1/16s", "1/32"]
FILTER_COUNT = 3
STEP_COUNT = 32


def lane_ranges(prefix, on, shape, length):
    ranges = {
        "on": (0, 1, on),
        "shape": (0, len(SHAPES) - 1, SHAPES.index(shape)),
        "length": (1, STEP_COUNT, length),
        "div": (0, len(DIVISIONS) - 1, DIVISIONS.index("1/16")),
        "swing": (50, 75, 50),
        "phase": (0, 100, 0),
        "tension": (0, 100, 50),
        "smooth": (1, 200, 10),
    }
    for step in range(1, STEP_COUNT + 1):
        ranges[f"step{step}"] = (0, 1, 0.5 if step % 2 == 0 else 0)
    return {prefix + name: value for name, value in ranges.items()}


def parameter_ranges():
    ranges = {
        "mix": (0, 100, 100),
        "output": (-24, 12, 0),
        "bypass": (0, 1, 0),
        "seed": (0, 999, 500),
        "tempo": (20, 300, 120),
    }
    ranges.update(lane_ranges("dly_", 1, "Steps", 16))
    ranges.update(lane_ranges("flt_", 0, "Sine", 12))
    ranges.update(lane_ranges("pan_", 0, "Triangle", 7))
    ranges.update({
        "dly_base": (0, 35, 0),
        "dly_depth": (0, 35, 10),
        "flt_type": (0, FILTER_COUNT - 1, 0),
        "flt_cutoff": (20, 20000, 2000),
        "flt_reso": (0.5, 10, 0.707),
        "flt_depth": (0, 4, 1),
        "pan_centre": (-1, 1, 0),
        "pan_depth": (0, 1, 0.5),
    })
    return ranges


def lane(prefix, shape, length, division="1/16", swing=50, tension=50, smooth=10, steps=()):
    values = {
        "on": 1,
        "shape": SHAPES.index(shape),
        "length": length,
        "div": DIVISIONS.index(division),
        "swing": swing,
        "tension": tension,
        "smooth": smooth,
    }
    if steps:
        for index in range(STEP_COUNT):
            values[f"step{index + 1}"] = steps[index % len(steps)]
    return {prefix + name: value for name, value in values.items()}


def preset(*lanes, **settings):
    values = dict(settings)
    for entry in lanes:
        values.update(entry)
    return values


PRESETS = {
    "Humanize - Gentle Push": preset(
        lane("dly_", "Steps", 16, steps=(0, 0.35, 0.1, 0.5)), dly_depth=8),
    "Humanize - Loose Wrist": preset(
        lane("dly_", "Bezier", 13, tension=80, smooth=20, steps=(0.1, 0.6, 0.2, 0.9, 0.3)), dly_depth=12),
    "Humanize - Late Snare": preset(
        lane("dly_", "Steps", 8, smooth=5, steps=(0, 0, 0, 0, 1, 0, 0, 0)), dly_depth=18),
    "Humanize - Drifting Hats": preset(
        lane("dly_", "Lorenz", 32, "1/8", smooth=30), dly_base=2, dly_depth=7, seed=117),
    "Swing - Classic 58": preset(
        lane("dly_", "Square", 2, swing=58, smooth=4), dly_depth=14),
    "Swing - Heavy 66": preset(
        lane("dly_", "Steps", 4, swing=66, smooth=6, steps=(0, 0.9)), dly_depth=22),
    "Swing - Triplet Lean": preset(
        lane("dly_", "Triangle", 6, "1/8t", swing=62), lane("pan_", "Sine", 12, "1/8t", swing=62),
        dly_depth=16, pan_depth=0.3),
    "Swing - Cross Grid": preset(
        lane("dly_", "Steps", 7, swing=60, steps=(0, 0.7, 0.2)), lane("flt_", "Saw", 5, swing=55),
        dly_depth=12, flt_cutoff=3000, flt_depth=1.5),
    "Motion - Slow Orbit": preset(
        lane("pan_", "Sine", 32, "1/8", smooth=40), lane("flt_", "Triangle", 24, "1/8", smooth=40),
        dly_depth=4, pan_depth=0.8, flt_cutoff=2500, flt_depth=1.2),
    "Motion - Polymeter Walk": preset(
        lane("dly_", "Sine", 16), lane("flt_", "Sine", 12), lane("pan_", "Sine", 7),
        dly_depth=9, flt_cutoff=1800, flt_depth=2, flt_reso=2),
    "Motion - Resonant Pulse": preset(
        lane("flt_", "Square", 6, "1/16t", smooth=3), flt_type=2, flt_cutoff=900, flt_reso=4,
        flt_depth=1.5, dly_depth=6),
    "Motion - Wide Quintuplets": preset(
        lane("dly_", "Saw", 5, "1/16q", smooth=8), lane("pan_", "Triangle", 10, "1/16q"),
        dly_depth=15, pan_depth=0.9),
    "Chaos - Logistic Hits": preset(
        lane("dly_", "Logistic", 16, smooth=3), dly_depth=25, seed=212),
    "Chaos - Strange Filter": preset(
        lane("flt_", "Lorenz", 16, smooth=5), flt_cutoff=1200, flt_reso=5, flt_depth=2.5, seed=731,
        dly_depth=5),
    "Chaos - Septuplet Swarm": preset(
        lane("dly_", "Logistic", 7, "1/16s"), lane("pan_", "Lorenz", 14, "1/16s"),
        dly_depth=20, pan_depth=1, seed=64),
    "Chaos - Full Weather": preset(
        lane("dly_", "Lorenz", 29, smooth=25), lane("flt_", "Logistic", 11, "1/8d", smooth=15),
        lane("pan_", "Lorenz", 19, "1/32"), dly_depth=30, flt_type=1, flt_cutoff=400, flt_depth=2,
        pan_depth=0.7, seed=903, mix=80),
}


def validated(overrides):
    ranges = parameter_ranges()
    values = {name: default for name, (_, _, default) in ranges.items()}
    for name, value in overrides.items():
        if name not in ranges:
            raise ValueError(f"unknown parameter {name}")
        minimum, maximum, _ = ranges[name]
        if not minimum <= value <= maximum:
            raise ValueError(f"{name}={value} is outside [{minimum}, {maximum}]")
        values[name] = value
    return values


def write(name, values):
    root = ElementTree.Element("ArpeSeqLFOVSTProState", version="1")
    for identifier, value in values.items():
        ElementTree.SubElement(root, "param", id=identifier, value=f"{value:.3f}")
    ElementTree.indent(root)
    text = ElementTree.tostring(root, encoding="unicode")
    (OUTPUT / f"{name}.preset").write_bytes(f'<?xml version="1.0" encoding="UTF-8"?>\n{text}\n'.encode("utf-8"))


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for name, overrides in PRESETS.items():
        write(name, validated(overrides))
    return 0


if __name__ == "__main__":
    sys.exit(main())
