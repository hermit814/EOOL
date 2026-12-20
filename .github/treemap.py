#!/usr/bin/env python3
"""Draw a treemap of every game's Game units as a PNG, for the Discord progress post and the README.

Usage:
    treemap.py CUR_DIR OUT.png [PREV_DIR]

Each directory holds <GAME>-<VERSION>-<CONFIG>_report/report.json, as for progress.py.

There are two panels in a row, "Shared engine" and "Game-specific code", each as wide as its own code.
The shared engine is the files two or more games have, by file name as progress.py decides it.
Each panel is headed by its name and, smaller, its code's match, as progress.py's third line sums it over every build.

There is one box per file, merging every game's and version's copy of it.
A box is sized by one copy's code bytes, the average over the copies.
It is green when every copy is complete, else grey to blue by the copies' matched code summed.
Blue's brightness rises in a straight line with the matched code.
With PREV_DIR, a file whose match changed in any copy gets an outline, or a yellow fill when too small for one.

The shared engine's top folders are columns, Core on the right, their folders stacked under labels.
The game-specific code has a block per game, oldest first, in the fewest rows of at most MAX_BLOCKS, split evenly.
Each row is as tall as its code, and each block as wide as its own.
A block is labelled with its game and its game-specific code's match.
Tiny files are raised to a minimum box, and narrow panels, columns and blocks to a minimum width.
Every folder's height also gets FOLDER_MIN under its label.

Every label is drawn. The headings share one font size, the largest down to MIN_FONT at which every heading fits.
The folder labels share another, and the block labels a third.
The image is wide and short, to stay readable on a phone without filling the screen.

This script needs Pillow and progress.py doesn't, so a failure here only costs the post its image.
"""
import json
import sys

from PIL import Image, ImageDraw, ImageFont

from progress import GAME_OF, GAMES, SHARED, VERSIONS, file_name, games_of, is_game, pct, report_path, summed

WIDTH, HEIGHT = 1000, 420
MARGIN = 4
GAP = 2
PANEL_GAP = 10
COLUMN_GAP = 5  # between the shared engine's folder columns, and between game blocks
MAX_BLOCKS = 3  # the most game blocks in a row
TITLE_FONT = 18  # the headings' largest size
PCT_SCALE = 0.7  # the match percentage's font size against its name's
HEADING = TITLE_FONT + 4
LABEL_FONT = 11  # the folder and block labels' largest size
LABEL = LABEL_FONT + 3
MIN_FONT = 9
FOLDER_MIN = 10  # the least height of a folder's or a block's boxes
OUTLINE = 4
MIN_BOX = 1  # the smallest unit box side, so that every unit shows as its own box
PHI = (1 + 5 ** 0.5) / 2
SURFACE = (0x1a, 0x1a, 0x19)
INK = (0xf0, 0xef, 0xec)
MATCHED = (0x1f, 0xa8, 0x4f)
PARTIAL = (0x39, 0x87, 0xe5)
UNMATCHED = (0x3c, 0x3c, 0x39)
CHANGED = (0xff, 0xd3, 0x3d)


def load(d, ver):
    """{unit path without the build's prefix: its measures and metadata} of the Game units, or None without a report."""
    path = report_path(d, ver)
    if not path.exists():
        return None
    units = {}
    for unit in json.loads(path.read_text())["units"]:
        if is_game(unit, ver):
            units[unit["name"].split("/", 1)[-1]] = unit
    return units


def match_state(unit):
    """What progress.py's list of changed units compares."""
    if unit is None:
        return "0.00", False
    fuzzy = float(unit.get("measures", {}).get("fuzzy_match_percent") or 0.0)
    return f"{fuzzy:.2f}", bool(unit.get("metadata", {}).get("complete"))


def changed_files(cur_dir, prev_dir):
    """The names of the files whose match changed in any version."""
    changed = set()
    for ver in VERSIONS if prev_dir else []:
        cur, prev = load(cur_dir, ver), load(prev_dir, ver)
        if cur and prev:
            changed |= {file_name(key) for key, unit in cur.items() if match_state(unit) != match_state(prev.get(key))}
    return changed


def squarify(values, x0, y0, x1, y1):
    """Rectangles for values sorted large to small, in d3.treemap's squarified layout."""
    boxes, total, i0, n = [], sum(values), 0, len(values)
    while i0 < n:
        dx, dy = x1 - x0, y1 - y0
        i1 = i0 + 1
        row = low = high = values[i0]
        alpha = max(dy / dx, dx / dy) / (total * PHI)
        beta = row * row * alpha
        best = max(high / beta, beta / low)
        while i1 < n:
            value = values[i1]
            beta = (row + value) * (row + value) * alpha
            ratio = max(max(high, value) / beta, beta / min(low, value))
            if ratio > best:
                break
            row, low, high, best, i1 = row + value, min(low, value), max(high, value), ratio, i1 + 1
        if dx < dy:  # a horizontal row across the top
            bottom = y0 + dy * row / total
            x = x0
            for value in values[i0:i1]:
                boxes.append((x, y0, x + dx * value / row, bottom))
                x += dx * value / row
            y0 = bottom
        else:  # a vertical column on the left
            right = x0 + dx * row / total
            y = y0
            for value in values[i0:i1]:
                boxes.append((x0, y, right, y + dy * value / row))
                y += dy * value / row
            x0 = right
        total -= row
        i0 = i1
    return boxes


def unit_boxes(values, x0, y0, x1, y1):
    """Boxes for values sorted large to small, tiny values raised until every box is at least MIN_BOX on a side."""
    width, height = x1 - x0, y1 - y0
    if width <= 0 or height <= 0:
        return []
    cell = (MIN_BOX + GAP) ** 2
    for _ in range(12):  # squarify's last cells can be thin: raise the floor until they fit
        floor = 0
        for _ in range(8):  # the floor grows the total, which lowers the bytes per pixel
            floor = cell * sum(max(v, floor) for v in values) / (width * height)
        boxes = [(round(bx0), round(by0), round(bx1) - GAP - 1, round(by1) - GAP - 1)
                 for bx0, by0, bx1, by1 in squarify([max(v, floor) for v in values], x0, y0, x1, y1)]
        if all(min(r - l, b - u) + 1 >= MIN_BOX for l, u, r, b in boxes):
            break
        cell *= 2
    return [(l, u, max(l, r), max(u, b)) for l, u, r, b in boxes]


def code(unit):
    return int(unit.get("measures", {}).get("total_code", 0))


def matched(unit):
    if unit.get("metadata", {}).get("complete"):
        return code(unit)
    return min(code(unit), int(unit.get("measures", {}).get("matched_code") or 0))


def merged(units):
    """One unit standing for a file's copies: complete when all are, its code and matched code summed."""
    return {"metadata": {"complete": all(unit.get("metadata", {}).get("complete") for unit in units)},
            "measures": {"total_code": sum(code(unit) for unit in units),
                         "matched_code": sum(matched(unit) for unit in units)}}


def color(unit):
    """Green when complete, else grey to blue by how much is matched, in a straight line."""
    if unit.get("metadata", {}).get("complete"):
        return MATCHED
    share = matched(unit) / code(unit)
    return tuple(round(u + (p - u) * share) for u, p in zip(UNMATCHED, PARTIAL))


def split_width(weights, total):
    """total split in proportion to weights, each share at least MIN_BOX + 1 so that its boxes still show."""
    floor = MIN_BOX + 1
    fixed = set()
    while True:
        free = total - floor * len(fixed)
        rest = sum(w for i, w in enumerate(weights) if i not in fixed) or 1
        widths = [floor if i in fixed else free * w / rest for i, w in enumerate(weights)]
        small = {i for i, w in enumerate(widths) if w < floor} - fixed
        if not small:
            return widths
        fixed |= small


def split_rows(items, most):
    """items in the fewest rows of at most most, as even as can be, the longer rows first."""
    if not items:
        return []
    count = -(-len(items) // most)
    sizes = [len(items) // count + (i < len(items) % count) for i in range(count)]
    return [items[sum(sizes[:i]):sum(sizes[:i + 1])] for i in range(count)]


def nbytes(boxes):
    return sum(size for size, _, _ in boxes)


def columns(folders):
    """The shared engine's columns as [{folder: bytes}], one per top folder, Core last."""
    found = {}
    for name, boxes in folders.items():
        found.setdefault(name.split("/")[0], {})[name] = nbytes(boxes)
    return [column for _, column in sorted(found.items(), key=lambda c: c[0] == "Core")]  # Core on the right


def column_weight(column, height):
    """A column's bytes over its boxes' height, the width at which a byte takes the same area in every column."""
    return sum(column.values()) / (height - len(column) * (LABEL + FOLDER_MIN))


def folder_boxes(panel_columns, x0, y0, x1, y1, after):
    """{folder: (rectangle, its label's room)} of a panel, its columns left to right, each column's folders stacked.
    A folder is LABEL and FOLDER_MIN tall plus its share of the rest. after is the room past the panel for labels."""
    widths = split_width([column_weight(c, y1 - y0) for c in panel_columns],
                         x1 - x0 - (len(panel_columns) - 1) * COLUMN_GAP)
    boxes, x = {}, x0
    for i, (column, width) in enumerate(zip(panel_columns, widths)):
        room = width + (COLUMN_GAP if i < len(panel_columns) - 1 else after) - 2 * GAP
        y, rest = y0, y1 - y0 - len(column) * (LABEL + FOLDER_MIN)
        for name, size in column.items():
            bottom = y + LABEL + FOLDER_MIN + rest * size / sum(column.values())
            boxes[name] = ((x, y, x + width, bottom), room)
            y = bottom
        x += width + COLUMN_GAP
    return boxes


def block_rows(blocks, height):
    """The game blocks' rows, and the bytes over boxes' height that make the panel's width, as column_weight."""
    rows = split_rows(list(blocks), MAX_BLOCKS)
    return rows, sum(nbytes(b) for b in blocks.values()) / (height - len(rows) * (LABEL + FOLDER_MIN)
                                                           - (len(rows) - 1) * COLUMN_GAP)


def block_boxes(blocks, rows, x0, y0, x1, y1, after):
    """{game: (rectangle, its label's room)}, each row as tall as its code, each block as wide as its own.
    A row is LABEL and FOLDER_MIN tall plus its share of the rest. after is the room past the panel for labels."""
    rest = y1 - y0 - len(rows) * (LABEL + FOLDER_MIN) - (len(rows) - 1) * COLUMN_GAP
    total = sum(nbytes(b) for b in blocks.values())
    boxes, y = {}, y0
    for row in rows:
        bottom = y + LABEL + FOLDER_MIN + rest * sum(nbytes(blocks[game]) for game in row) / total
        widths = split_width([nbytes(blocks[game]) for game in row], x1 - x0 - (len(row) - 1) * COLUMN_GAP)
        x = x0
        for i, (game, width) in enumerate(zip(row, widths)):
            boxes[game] = ((x, y, x + width, bottom), width + (COLUMN_GAP if i < len(row) - 1 else after) - 2 * GAP)
            x += width + COLUMN_GAP
        y = bottom + COLUMN_GAP
    return boxes


def font(size, scale=1.0):
    return ImageFont.load_default(size=max(1, round(size * scale)))


def fit_size(draw, size, lines):
    """The largest font size from size down to MIN_FONT at which every line fits its width, else MIN_FONT.
    Each line is a ([(text, font scale)], width) pair."""
    while size > MIN_FONT and any(sum(draw.textlength(text, font=font(size, scale)) for text, scale in pieces) > width
                                  for pieces, width in lines):
        size -= 1
    return size


def heading(draw, x, baseline, name, percent, size):
    """name and, smaller, percent on one baseline."""
    draw.text((x, baseline), name + " ", font=font(size), fill=INK, anchor="ls")
    draw.text((x + draw.textlength(name + " ", font=font(size)), baseline), percent, font=font(size, PCT_SCALE),
              fill=INK, anchor="ls")


def percent_of(lines, names):
    """The summed match of progress.py's lines names."""
    return f"{pct({key: sum(lines[name][key] for name in names) for key in ('fuzzy_code', 'total_code')}, 'fuzzy_code', 'total_code'):.2f}%"


def main():
    cur_dir, out, prev_dir = sys.argv[1], sys.argv[2], (sys.argv[3] if len(sys.argv) > 3 else None)
    changed = changed_files(cur_dir, prev_dir)
    copies = {}  # file name: (its folder, [its unit in each version that has code in it])
    sizes = {}  # version: {unit key: code bytes}
    for ver in VERSIONS:
        for key, unit in (load(cur_dir, ver) or {}).items():
            sizes.setdefault(ver, {})[key] = code(unit)
            if not code(unit):
                continue
            parts = key.split("/")[1:]  # without the game's source folder
            # the tree's folder names, since Incredibles' units keep HI's GAME
            folder = "/".join([{"GAME": "Game"}.get(p, p) for p in parts[:-1] if p != "Engine"][:2]) or "(top)"
            copies.setdefault(file_name(key), (folder, []))[1].append(unit)
    games = games_of(sizes)
    shared, blocks = {}, {game: [] for game in reversed(GAMES)}  # {folder: [(bytes, unit, file)]}, {game: [...]}
    for name, (folder, units) in copies.items():
        box = (sum(code(unit) for unit in units) / len(units), merged(units), name)
        if len(games[name]) > 1:
            shared.setdefault(folder, []).append(box)
        else:
            blocks[next(iter(games[name]))].append(box)
    shared = dict(sorted(shared.items(), key=lambda folder: -nbytes(folder[1])))
    blocks = {game: boxes for game, boxes in blocks.items() if boxes}
    lines = summed(cur_dir)[0]

    height = HEIGHT - 2 * MARGIN - HEADING
    panels = []  # (name, percentage, weight)
    if shared:
        shared_columns = columns(shared)
        panels.append((SHARED, percent_of(lines, [SHARED]), sum(column_weight(c, height) for c in shared_columns)))
    if blocks:
        rows, weight = block_rows(blocks, height)
        panels.append(("Game-specific code", percent_of(lines, [f"{game}-specific" for game in blocks]), weight))
    widths = split_width([weight for *_, weight in panels], WIDTH - 2 * MARGIN - (len(panels) - 1) * PANEL_GAP)
    titles, labels = [], []  # (x, name, percentage, room); (name, percentage, rectangle, room, boxes)
    x = MARGIN
    for i, ((name, percent, _), width) in enumerate(zip(panels, widths)):
        after = PANEL_GAP if i < len(panels) - 1 else MARGIN
        titles.append((x, name, percent, width + after - 2 * GAP))
        top = MARGIN + HEADING
        if name == SHARED:
            for folder, (rect, room) in folder_boxes(shared_columns, x, top, x + width, HEIGHT - MARGIN, after).items():
                labels.append((folder, "", rect, room, shared[folder]))
        else:
            for game, (rect, room) in block_boxes(blocks, rows, x, top, x + width, HEIGHT - MARGIN, after).items():
                labels.append((game, percent_of(lines, [f"{game}-specific"]), rect, room, blocks[game]))
        x += width + PANEL_GAP

    image = Image.new("RGB", (WIDTH, HEIGHT), SURFACE)
    draw = ImageDraw.Draw(image)
    title_size = fit_size(draw, TITLE_FONT, [([(name + " ", 1.0), (percent, PCT_SCALE)], room)
                                             for _, name, percent, room in titles])
    folder_size = fit_size(draw, LABEL_FONT, [([(name, 1.0)], room) for name, percent, _, room, _ in labels
                                              if not percent])
    block_size = fit_size(draw, LABEL_FONT, [([(f"{name} {percent}", 1.0)], room) for name, percent, _, room, _ in labels
                                             if percent])
    for x, name, percent, _ in titles:
        heading(draw, x, MARGIN + TITLE_FONT, name, percent, title_size)
    outlines = []
    for name, percent, (x0, y0, x1, y1), _, boxes in labels:
        draw.text((x0, y0 + LABEL_FONT), f"{name} {percent}".rstrip(), font=font(block_size if percent else folder_size),
                  fill=INK, anchor="ls")
        boxes = sorted(boxes, key=lambda box: -box[0])
        for (_, unit, file), box in zip(boxes, unit_boxes([box[0] for box in boxes], x0, y0 + LABEL, x1 + GAP, y1)):
            draw.rectangle(box, fill=color(unit))
            if file in changed:
                outlines.append(box)
    for box in outlines:  # last, so that no neighbour covers one
        if min(box[2] - box[0], box[3] - box[1]) < 2 * OUTLINE + 1:  # too small for an outline around a 2 px hole
            draw.rectangle(box, fill=CHANGED)
        else:
            draw.rectangle(box, outline=CHANGED, width=OUTLINE)
    image.save(out)


if __name__ == "__main__":
    main()
