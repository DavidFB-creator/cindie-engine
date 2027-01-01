"""Can a map be finished? It jumps from every place that can be reached, as the engine would, and says what nobody can get to.

    python check_map.py assets/maps/cave.txt --run 330 --jump 930 --gravity 2600 --tile 48 --body 27x39

The letters are those of the example caves: P is the start, F the goal, o what has to be reached, # solid, = a ledge, and ^ kills. Change
them with --start, --goal, --want, --solid, --ledge and --deadly. A map without a goal, such as an arena, only has its coins looked at. It needs nothing but Python.
"""
import argparse
import math
import pathlib
import sys

DT = 1 / 60
SKIN = 0.01


class World:
    def __init__(self, rows, o):
        self.rows, self.o, self.size = rows, o, o.tile
        self.w, self.h = map(float, o.body.split("x"))
        self.height, self.width = len(rows), max(map(len, rows))

    def at(self, column, row):
        return self.rows[row][column] if 0 <= row < self.height and 0 <= column < len(self.rows[row]) else " "

    def span(self, start, long):
        return range(math.floor((start + SKIN) / self.size), math.floor((start + long - SKIN) / self.size) + 1)

    def across_stops(self, column, y):
        return any(self.at(column, row) in self.o.solid for row in self.span(y, self.h))

    def down_stops(self, row, x, ledges):
        return any(self.at(c, row) in self.o.solid or (ledges and self.at(c, row) in self.o.ledge) for c in self.span(x, self.w))

    def move(self, x, y, vx, vy):
        """The same as tiles_move(). Where it ends, its speed downwards, and whether it is on the floor."""
        far = vx * DT
        if far:
            way = 1 if far > 0 else -1
            front = x + self.w - SKIN if far > 0 else x + SKIN
            for column in range(math.floor(front / self.size) + way, math.floor((front + far) / self.size) + way, way):
                if self.across_stops(column, y):
                    x, far = column * self.size - self.w if way > 0 else (column + 1) * self.size, 0
                    break
            x = min(max(x + far, 0), self.width * self.size - self.w)
        far, falls = vy * DT, vy >= 0
        way = 1 if falls else -1
        front = y + self.h - SKIN if falls else y + SKIN
        for row in range(math.floor(front / self.size) + way, math.floor((front + far + (2 * SKIN if falls else 0)) / self.size) + way, way):
            if self.down_stops(row, x, falls):
                return x, row * self.size - self.h if falls else (row + 1) * self.size, 0, falls
        return x, y + far, vy, False

    def touched(self, x, y):
        return {(c, r) for r in self.span(y, self.h) for c in self.span(x, self.w)}

    def deadly(self, x, y):
        return y > self.height * self.size or any(self.at(c, r) in self.o.deadly for r in self.span(y + self.h * 0.6, self.h * 0.4) for c in self.span(x + self.w * 0.2, self.w * 0.6))

    def flies(self, x, y, vx, vy, steer):
        """Goes on until it lands or dies. Where it lands, or None, and all that it has touched. With steer, it lets go after a while."""
        seen = set()
        for step in range(600):
            vy = min(vy + self.o.gravity * DT, self.o.fall)
            x, y, vy, floor = self.move(x, y, vx if steer is None or step < steer else 0, vy)
            if self.deadly(x, y):
                return None, seen
            seen |= self.touched(x, y)
            if floor:
                return (x, y), seen
        return None, seen


def reach(world, x, y):
    o, run, jump = world.o, world.o.run * world.o.margin, world.o.jump * math.sqrt(world.o.margin)
    quarter = world.size / 4
    place, seen = world.flies(x, y, 0, 0, None)
    found, todo, goes = set(), [place] if place else [], {}
    spot = lambda at: (round(at[0] / quarter), round(at[1]))
    while todo:
        x, y = todo.pop()
        key = spot((x, y))
        if key in found:
            continue
        found.add(key)
        ways, touched = goes.setdefault(key, (set(), set()))
        for way in (-1, 1):
            walk = world.flies(x, y, way * quarter / DT, 0, 1)  # a quarter of a tile to one side, and it falls if there is no floor
            slip = world.flies(x, y, way * run, 0, None)
            for tried in [walk, slip] + [world.flies(x, y, way * run, -jump, steer) for steer in (None, 8, 16, 26)]:
                seen |= tried[1]
                touched |= tried[1]
                if tried[0]:
                    todo.append(tried[0])
                    ways.add(spot(tried[0]))
        up, more = world.flies(x, y, 0, -jump, None)
        seen |= more
        touched |= more
        if up:
            todo.append(up)
            ways.add(spot(up))
    return seen, goes


def no_way_out(world, goes, goals):
    """The places where one can get to, and from which the goal cannot be reached any more: one of them for each tile."""
    come = {}
    for here, (ways, _) in goes.items():
        for there in ways:
            come.setdefault(there, []).append(here)
    todo = [here for here, (_, touched) in goes.items() if touched & set(goals)]
    good = set(todo)
    while todo:
        for before in come.get(todo.pop(), []):
            if before not in good:
                good.add(before)
                todo.append(before)
    return sorted({(int((x * world.size / 4 + world.w / 2) // world.size), int((y + world.h - SKIN) // world.size)) for x, y in goes if (x, y) not in good})


def main():
    p = argparse.ArgumentParser(description="Can a map be finished?")
    p.add_argument("map")
    for name, value, what in (("run", 330, "speed to the sides"), ("jump", 930, "speed upwards"), ("gravity", 2600, "how much it falls"), ("fall", 1100, "the fastest that it falls"), ("tile", 48, "size of a tile"), ("margin", 0.9, "how much of a perfect jump players do: 1 is perfect")):
        p.add_argument(f"--{name}", type=float, default=value, help=what)
    p.add_argument("--body", default="27x39", help="size of whoever plays")
    for name, value in (("start", "P"), ("goal", "F"), ("want", "o"), ("solid", "#"), ("ledge", "="), ("deadly", "^")):
        p.add_argument(f"--{name}", default=value)
    o = p.parse_args()
    rows = pathlib.Path(o.map).read_text(encoding="utf-8").rstrip().split("\n")
    world = World(rows, o)
    where = {c: [(x, y) for y, row in enumerate(rows) for x, one in enumerate(row) if one in c] for c in (o.start, o.goal, o.want)}
    if len(where[o.start]) != 1:
        sys.exit(f"there has to be one start, {o.start}, and there are {len(where[o.start])}")
    column, row = where[o.start][0]
    seen, goes = reach(world, (column + 0.5) * world.size - world.w / 2, (row + 1) * world.size - world.h)
    high = o.jump**2 / (2 * o.gravity) / o.tile
    long = o.run * 2 * o.jump / o.gravity / o.tile
    print(f"{world.width} x {world.height} tiles. A perfect jump goes {high:.1f} tiles up, and {long:.1f} across on flat ground.")
    lost = [(name, at) for name in (o.goal, o.want) for at in where[name] if at not in seen]
    for name, (x, y) in lost:
        print(f"nobody can reach the {name} in column {x}, row {y} (from 0)")
    stuck = no_way_out(world, goes, where[o.goal]) if where[o.goal] and not any(name == o.goal for name, _ in lost) else []
    for x, y in stuck[:8]:
        print(f"from column {x}, row {y} the {o.goal} cannot be reached any more: a way out, or something that kills")
    if len(stuck) > 8:
        print(f"and from {len(stuck) - 8} places more")
    if not where[o.goal]:
        print(f"it has no goal, {o.goal}: is it an arena?")
    print(f"{'BAD' if lost or stuck else 'ok '} {sum(len(where[c]) for c in (o.goal, o.want)) - len(lost)} of {sum(len(where[c]) for c in (o.goal, o.want))} can be reached")
    return bool(lost or stuck)


if __name__ == "__main__":
    sys.exit(main())
