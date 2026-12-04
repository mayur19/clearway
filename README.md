# Clearway

Clearway takes a building model from the architects and the engineers, puts it all in one place, and finds every spot where things collide. A duct runs through a beam, a pipe goes straight through a wall, a cable tray has no room around it. It then keeps track of those clashes as new versions of the model arrive, so the team can see what was fixed, what is still open and who signed off on what.

The target is a hospital-sized job: 2 million objects and 50 million triangles. That has to be checked in seconds on an ordinary 4-core machine with no graphics card, and the answer has to be right. Every real clash must be found, and the list must not be padded with fake ones.

This repository is early. The foundations and the yardsticks are in place. The engine that has to meet them is not. Everything left is listed in [docs/TASKS.md](docs/TASKS.md), and the exact rules are in [docs/SPEC.md](docs/SPEC.md).

## Stack

- **Engine and tools:** C++20 built with CMake, with no third-party libraries. The geometry, file formats, HTTP server, JSON reader and test runner are all in this repository.
- **Viewer:** TypeScript compiled with `tsc` and served by `clearwayd`. The 3D view will be a CPU software renderer drawing into a canvas, because the target machine has no GPU.
- **Benchmarks:** `cwbench` measures the budgets. Playwright will measure the viewer's frame times.
- **Data:** generated. There are no real building files in the repo or the tests.

## Where things stand

| Area | Done | Pending |
|---|---|---|
| Building generator | Seeded hospital-scale generator with four profiles, ten revisions, planted clashes and near misses, and per-bay independence. The digest is pinned | Rotated, sloped and curved elements, dense plant rooms, reopen and split/merge cases (M12) |
| Ground truth | Truth per revision with stable keys. The reference checker reproduces it exactly: 21/21 runs | Clearance values in truth (CW-1212) |
| Mesh file `.cwm` | Writer and reader with checksums. Every single-bit flip and every truncation is rejected | Streaming, memory-mapped and parallel readers; the fast decode path (M1) |
| Reference checker | Exact convex separating-axis depth and triangle distances. Slow by design | Nothing: it is the yardstick |
| Scorer | Found, missed, wrong kind, false rate and near misses reported; pass at < 1% false | Value checks (CW-1212) |
| Tracking checker | Checks ids, statuses and resolved lists across ten revisions, and catches every planted mistake in its tests | Split/merge and reopen rules (CW-711, CW-703) |
| Clash engine | Stub | Broad phase, exact narrow phase, 4-core parallelism, incremental re-check (M4, M5, M8) |
| Exchange format | Stub | Reader and writer for the open text exchange format, lossless both ways (M2) |
| Rules | Default rules in code | Rule files, exclusions, lagging, access zones (M6) |
| Tracker | Stub | Matching across revisions, including re-created elements (M7) |
| Viewer | Plan view of one floor, plus the clash list from the reference | CPU 3D renderer, section box, picking, viewpoints (M9) |
| Server | Summary, plan and clash endpoints on the dev profile | Engine-backed checks, projects, uploads, progress (M10) |
| Benchmarks | Budget file and harness. Two budgets measurable today | Everything else (M11) |

### The bars today

`make bars` prints this table:

| Bar | Result |
|---|---|
| Ground truth: the reference finds exactly the planted clashes (dev and small in all 10 revisions, medium in revision 0) | 21 / 21 |
| Accuracy: the engine finds every planted clash with < 1% false (4 profiles × 10 revisions) | 0 / 40 (blocked by CW-501) |
| Tracking: ids and statuses carried across 10 revisions (4 profiles) | 0 / 4 (blocked by CW-701) |
| Lossless exchange round trip (4 profiles × 2 directions) | 0 / 8 (blocked by CW-202) |
| Budgets met (full scale, 4 cores) | 0 / 12 |

On the development machine, the slow reference checker took 275 s for the full profile with a single thread. It found all 986 planted clashes in revision 0 with none false. The engine budget for the same job is 10 s on 4 cores. The two budgets measurable today both miss: generating and encoding the full model takes about 3.0 s on one thread against a 0.9 s budget, and decoding mesh files runs at about 520 MB/s against 1,500 MB/s.

### Full profile

| | |
|---|---|
| Floors | 26, plus a roof layer |
| Bays | 64 × 64 per floor (106,496 in total) |
| Elements | 2,029,321 |
| Triangles | 54,206,764 |
| Planted clashes in revision 0 | 986 |
| Near misses in revision 0 | 738 |

## Running it

```sh
make test             # build and run the unit tests
make bars             # every bar in one table
make bench            # budgets (meaningful only on a 4-core machine)
./build/cwgen --profile full --count
./build/cwgen --profile small --rev 3 --out small.cwm --truth small-truth.csv
./build/cwref --profile medium --rev 0          # reference check, graded
./build/cwcheck --profile medium --rev 0        # engine check (blocked for now)
./build/cwscore --profile small --rev 3 --report report.csv
make serve            # viewer at http://127.0.0.1:8137
```

The viewer needs `tsc`. Run `npm install` in `web/` if it isn't already on the machine.

## How the yardsticks work

The generator builds a grid of structural bays, each with a slab, a column, beams, partition walls, and a ceiling void packed with ducts, pipes, a cable tray and hangers. Plenty of things touch, and none overlap or crowd each other under the default rules.

Some bays then get one extra element placed on purpose. Each one is chosen to be either a clash or a deliberate near miss:
- a duct 150 mm into a beam,
- a pipe through a wall,
- a pipe sitting inside a duct,
- a pipe 30 mm or 49 mm under a tray that needs 50,
- a duct only 2 mm into a beam,
- near misses: 0.5 mm into a beam, or 51 or 60 mm under a tray.

Across ten revisions the planted elements come and go, creep along by 15 mm, or get deleted and redrawn under a new id.

The truth is known without running any clash code. The slow reference checker confirms it every time `make bars` runs, which is what lets the scorer grade a 2-million-object result exactly.

## Layout

```
src/common     hashing, vectors, JSON, the not-implemented helper
src/model      elements, parts, shapes, clash types
src/geom       exact convex geometry (the reference maths)
src/mesh       the .cwm file format
src/gen        the building generator and its ground truth
src/ref        the reference clash checker
src/score      report grading and CSV files
src/track      tracking checker and tracker stub
src/rules      clash rules
src/exchange   exchange format reader and writer (stubs)
src/bvh        broad phase (stub)
src/engine     production engine (stub)
src/server     small HTTP server
tools/         command-line tools and clearwayd
tests/         unit tests
bench/         budgets.json
web/           viewer
docs/          SPEC.md and TASKS.md
```

## Licence

MIT. See [LICENSE](LICENSE).
