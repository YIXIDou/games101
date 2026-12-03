"""Plot first photon hits at floor height as an equal-scale XZ scatter plot."""

import argparse
import csv
import math
from pathlib import Path


def read_floor_hits(csv_path, floor_y):
    points = []
    hit_count = 0
    with csv_path.open(newline="", encoding="utf-8-sig") as stream:
        rows = csv.DictReader(stream)
        if not {"x", "y", "z"}.issubset(rows.fieldnames or ()):
            raise ValueError("CSV must contain x, y and z columns.")

        for row in rows:
            x, y, z = (float(row[axis]) for axis in ("x", "y", "z"))
            if not all(math.isfinite(value) for value in (x, y, z)):
                raise ValueError(f"Non-finite coordinate on CSV line {rows.line_num}.")
            hit_count += 1
            if abs(y - floor_y) < 1e-3:
                points.append((x, z))

    if not points:
        raise ValueError(f"No photon hits at floor height Y={floor_y:g}.")
    return points, hit_count


def write_scatter_svg(points, output_path):
    x_values, z_values = zip(*points)
    # Use the same world-space span and pixel scale on both axes.
    span = 1.05 * max(max(x_values) - min(x_values), max(z_values) - min(z_values), 1)
    x_min = (max(x_values) + min(x_values) - span) / 2
    z_min = (max(z_values) + min(z_values) - span) / 2
    left, top, side = 76, 60, 520
    right, bottom = left + side, top + side
    scale = side / span

    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="640" height="644" viewBox="0 0 640 644">',
        '<title>First photon hits on the floor</title>',
        '<rect width="640" height="644" fill="white"/>',
        '<g font-family="sans-serif" fill="#243447">',
        f'<text x="{left}" y="34" font-size="20">First photon hits on the floor (n={len(points)})</text>',
    ]
    for tick in range(6):
        fraction = tick / 5
        px = left + side * fraction
        py = bottom - side * fraction
        svg.extend([
            f'<path d="M{px:g},{top} V{bottom} M{left},{py:g} H{right}" stroke="#e0e6ed"/>',
            f'<text x="{px:g}" y="{bottom + 20}" text-anchor="middle" font-size="12">{x_min + span * fraction:.1f}</text>',
            f'<text x="{left - 8}" y="{py + 4:g}" text-anchor="end" font-size="12">{z_min + span * fraction:.1f}</text>',
        ])
    svg.extend([
        f'<rect x="{left}" y="{top}" width="{side}" height="{side}" fill="none" stroke="#76869a"/>',
        f'<text x="{left + side / 2:g}" y="{bottom + 46}" text-anchor="middle">X</text>',
        f'<text x="20" y="{top + side / 2:g}" text-anchor="middle">Z</text>',
        '</g>',
        '<g fill="#2563a6" fill-opacity="0.5">',
    ])
    for x, z in points:
        px = left + (x - x_min) * scale
        py = bottom - (z - z_min) * scale
        svg.append(f'<circle cx="{px:.2f}" cy="{py:.2f}" r="2"/>')
    svg.extend(['</g>', '</svg>'])
    output_path.write_text("\n".join(svg) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path, help="photon_hits.csv from --check-photons")
    parser.add_argument("--floor-y", type=float, default=0.0, help="floor Y coordinate (default: 0)")
    parser.add_argument("--output", type=Path, help="output SVG path")
    args = parser.parse_args()
    output = args.output or args.csv.with_name("photon_floor_xz.svg")
    if output.resolve() == args.csv.resolve():
        parser.error("the input CSV and output SVG must use different paths")
    try:
        points, hit_count = read_floor_hits(args.csv, args.floor_y)
        write_scatter_svg(points, output)
    except (OSError, ValueError, TypeError, csv.Error) as error:
        parser.exit(1, f"{error}\n")
    print(f"CSV hits={hit_count}, floor hits={len(points)}")
    print(f"Plot saved to {output}")


if __name__ == "__main__":
    main()
