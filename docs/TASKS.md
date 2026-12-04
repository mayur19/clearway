# Clearway tasks

This is everything left to build. Sizes are relative:
- **S:** a focused change.
- **M:** a solid piece of work with tests.
- **L:** a subsystem.
- **XL:** a hard subsystem with its own measurements.

Each task's "Done when" column says how to tell it is finished. Most of those checks run through `cwbars`, `cwbench` or the unit tests. Task ids that appear in the code (stubs, budgets, API errors) are defined here, and a unit test enforces that.

What already exists is listed in the README.

## M1 Foundations and the mesh file

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-101 | M | Streaming `.cwm` reader that yields one chunk at a time without loading the file | Full profile reads with peak memory under 64 MiB beyond the current chunk |
| CW-102 | M | Memory-mapped `.cwm` reader with zero-copy vertex and index views | Decoding a medium file allocates no per-vertex memory; existing corruption tests pass on it |
| CW-103 | M | Parallel chunk decoding across 4 threads with ordered output | Element order identical to the single-thread reader; 3x faster on 4 cores |
| CW-104 | S | `.cwm` element index (GUID → file offset) appended as an optional trailing section | Random access to any element in under 1 ms on the full file; old readers still reject unknown trailers |
| CW-105 | M | Model diff: elements added, removed, changed between two `.cwm` files, by GUID and geometry digest | Diff of two generated revisions lists exactly the planted changes |
| CW-106 | M | Per-element geometry digest stable across vertex order and triangle rotation | Same digest for a part and its re-indexed copy; different for any moved vertex |
| CW-107 | L | Shared vertex pools and part instancing in the file format (version 2) with a converter from version 1 | Full profile file shrinks by at least 40% and round-trips to identical elements |
| CW-108 | L | Decode fast path: bulk copy of vertex blocks, validation vectorised | B09 met (>= 1,500 MB/s on medium, 4 cores) |
| CW-109 | M | Model statistics tool: counts by category, system, floor; triangle histogram; bounds | Output for every profile matches `cwgen --count` |
| CW-110 | M | Fuzz harness for the `.cwm` reader (structure-aware mutations, 10 million cases) | No crash, hang or accepted corrupt file across the run |
| CW-111 | S | Units and coordinate frame metadata in the file header (version 2) | Files carry units; reader converts metres and feet to millimetres exactly |
| CW-112 | M | Model validation pass: open shells, flipped normals, degenerate triangles, non-convex parts flagged | Validator reports every defect planted by the CW-1210 generator mode |

## M2 Exchange format reader and writer

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-201 | XL | Physical-file reader: lexer, entity parser, reference resolution, streaming over files of tens of GB | Full-profile export (CW-202) imports to an identical model; B05 met |
| CW-202 | L | Physical-file writer with deterministic entity numbering and shortest round-trip number formatting | model → text → model gives equal `.cwm` digests on every profile; B06 met |
| CW-203 | M | 22-character base-64 GUID encoding and decoding | All 2^128 edge patterns in the test table round-trip; invalid strings rejected |
| CW-204 | M | Shortest round-trip double formatting and exact parsing, without the platform's printf | 10 million random doubles and every generated coordinate round-trip bit for bit |
| CW-205 | L | Spatial structure: site, building, storeys; elements placed on their storey | Generated floors appear as storeys; storey of each element survives the round trip |
| CW-206 | M | Systems and grouping relationships written and read | Every element's system survives model → text → model |
| CW-207 | L | Local placements and transformation chains resolved to world coordinates | Hand-built nested-placement fixtures land within 1e-9 mm of expected |
| CW-208 | L | Unknown entities preserved verbatim and written back in place | A file with 30 unmodelled entity types round-trips byte for byte |
| CW-209 | M | Text → model → text byte identity for Clearway-written files | Holds on every profile and revision |
| CW-210 | L | Extruded area solids tessellated to closed convex parts | Profile and rectangle fixtures match analytic volume to 1e-6 |
| CW-211 | L | Swept disk solids (pipes along polylines) tessellated with exact joints | Bent pipe fixtures closed, outward and within 0.1 mm of the analytic surface |
| CW-212 | XL | Boolean results (openings cut from walls) evaluated to triangle meshes | Wall-with-opening fixtures exact; doors and windows leave correct holes |
| CW-213 | M | Mapped items and instanced representations expanded | Instanced fixtures expand to the right count and placement |
| CW-214 | M | Header section parsing and writing (description, schema, file name) | Header survives the round trip; unknown schemas rejected cleanly |
| CW-215 | L | Error recovery: report malformed entities with line and column, keep reading | A corrupted 1 GB file reports every planted error and imports the rest |
| CW-216 | M | Parallel import: entity scan in parallel, resolution in a second pass | 3x speed-up on 4 cores on the full-profile export |
| CW-217 | M | Exchange round-trip runner covering every profile and revision (`cwround` across the grid) | `cwbars` round trip 8/8 |
| CW-218 | L | Generated "foreign" files: other numbering, placements, representations, unknown entities | Reader passes a 200-file generated corpus with known expected models |

## M3 Geometry kernel

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-301 | L | Fast exact convex-convex overlap test (separating axis with early exit, precomputed axes) | Agrees with the reference on 10 million random part pairs; 20x faster |
| CW-302 | L | Penetration depth for convex parts without testing every edge pair | Matches the reference depth within 1e-9 on random pairs |
| CW-303 | L | Convex-convex distance by an iterative closest-feature method with exact fallback | Matches reference distance within 1e-9 on random pairs, including near-parallel faces |
| CW-304 | M | Robust predicates for near-degenerate cases (orientation and coplanarity with error bounds) | Adversarial fixtures (sliver triangles, 1e-12 gaps) give reference answers |
| CW-305 | XL | Convex decomposition of non-convex closed meshes from exchange files | Decomposed parts union back to the input within 1e-9; clash answers match a non-convex reference |
| CW-306 | XL | Exact non-convex clash test (triangle-triangle intersection plus containment by ray parity) | Agrees with CW-305 + convex tests on the non-convex corpus |
| CW-307 | M | Triangle-triangle intersection test with coplanar handling | Passes the classic degenerate fixture set |
| CW-308 | M | Point-in-closed-mesh test robust to rays through edges and vertices | 1 million random points against generated solids agree with the analytic answer |
| CW-309 | L | Signed penetration depth for non-convex pairs (definition and computation) | Matches hand-worked fixtures; definition added to SPEC §3 |
| CW-310 | M | Clash location: a representative point and the overlap box for each clash | Points lie inside both elements for every planted hard clash |
| CW-311 | M | Mesh simplification for far-away rendering that never shrinks a part | Simplified meshes contain the original; triangle count down 80% on pipes |
| CW-312 | M | Oriented bounding boxes for long thin parts | OBB volume within 5% of the part volume for pipes and beams at any rotation |
| CW-313 | L | SIMD batch kernels for box-box and point-triangle work | 4x throughput over scalar on the narrow-phase microbench |
| CW-314 | M | Numerical audit: every geometric routine documented with its error bound | SPEC appendix lists bounds; tests probe each at the edge |

## M4 Broad phase

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-401 | XL | BVH over element parts, built in parallel with binned SAH | B04 met (full profile build <= 4 s on 4 cores) |
| CW-402 | M | Flat, cache-friendly node layout with 32-byte nodes | Traversal 2x faster than the pointer version on the full profile |
| CW-403 | L | Refit and partial rebuild for revisions without a full rebuild | Refit after a generated revision under 300 ms on the full profile |
| CW-404 | L | Self-pair traversal returning candidate pairs within a reach | Candidate set is a superset of the reference's tested pairs on every profile |
| CW-405 | M | Reach per category pair from the rules, not one global reach | Candidate count drops by at least 30% on the full profile with identical results |
| CW-406 | L | Uniform grid broad phase as an alternative, with automatic choice | Both give identical candidate sets; the chooser picks the faster on each profile |
| CW-407 | M | Same-system and touching-contact filtering before the narrow phase | Narrow phase calls drop by 90% with identical results |
| CW-408 | M | Candidate pair stream in fixed-size batches for the worker pool | Memory for candidates stays under 256 MiB on the full profile |
| CW-409 | L | Two-model broad phase (architecture against services) for federated checks | Federated check equals the single-model check on the merged model |
| CW-410 | M | Spatial query API: elements in a box, near a point, along a ray | Matches brute force on 100,000 random queries |
| CW-411 | S | BVH statistics and a debugging dump | Dump renders as a plan overlay in the viewer |
| CW-412 | M | BVH persisted next to the `.cwm` file and validated by digest | Reloading the full-profile BVH takes under 500 ms |

## M5 Clash engine

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-501 | XL | The engine: broad phase, exact narrow phase, rules, sorted output | `cwbars` accuracy 40/40; B01 and B12 met |
| CW-502 | M | Exact agreement suite: engine vs reference on dev, small and medium, all revisions | Zero differences, including reported values within 1e-9 |
| CW-503 | M | Hard-clash short-circuit: stop at the first part pair over tolerance | Same results; narrow phase 2x faster on hard-heavy models |
| CW-504 | M | Clearance short-circuit: stop once any part pair is under the rule | Same results and reported minimum distance still exact |
| CW-505 | L | Clash grouping: clashes sharing an element and location collapse into one issue | Grouping on generated clusters matches the expected groups |
| CW-506 | M | Clash values: depth and distance reported exactly as the reference | Values match to 1e-9 on every planted clash |
| CW-507 | L | Checks scoped by floor, zone, system or category | Scoped results equal the filtered full result on every profile |
| CW-508 | M | Cancellation and progress reporting during long checks | A check can be cancelled within 100 ms; progress is monotonic |
| CW-509 | L | Deterministic output under any thread count | 1, 2 and 4 threads give byte-identical reports |
| CW-510 | M | Duplicate geometry detection (same element modelled twice) as its own clash kind | Generated duplicates found, never reported as hard clashes |
| CW-511 | L | Large-model mode: process the full profile floor by floor within the memory budget | B03 met with identical results |
| CW-512 | M | Engine self-check mode that re-tests a random sample with the reference | Sample of 10,000 pairs agrees on every profile |
| CW-513 | M | Report writer for CSV, JSON and the issue format (M13) | Every format re-reads to the same clash list |
| CW-514 | L | Tolerance sweep: report how the clash count changes over a range of tolerances in one pass | Sweep results equal separate runs at each tolerance |

## M6 Rules

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-601 | L | Rule model: per category pair, per system pair, per element-property overrides | Default rules expressible; generated rule sets apply correctly |
| CW-602 | M | Rule file format with line and column errors | Every malformed sample reports the right location |
| CW-603 | M | Exclusions: element pairs, categories or zones never tested | Excluded planted clashes vanish; nothing else changes |
| CW-604 | M | Insulation and lagging: clearance measured from an inflated envelope | Inflated-pipe fixtures report distances reduced by the lagging thickness |
| CW-605 | L | Access zones: required empty space in front of equipment as virtual solids | Planted obstructions in access zones are found |
| CW-606 | M | Rule precedence and conflict reporting | Conflicting rule fixtures produce the documented winner and a warning |
| CW-607 | L | Rule test runner: a rule set plus fixtures with expected clashes | 50 rule fixtures pass |
| CW-608 | M | Per-discipline tolerances (structure 1 mm, services 5 mm) | Mixed-tolerance fixtures classified correctly |
| CW-609 | M | Clearance by direction (above, below, beside) | Directional fixtures match hand-worked results |
| CW-610 | S | Rule set digest recorded in every report | Reports state which rules produced them |
| CW-611 | M | Rule editor screen in the viewer | Edits round-trip through the rule file format |
| CW-612 | L | Rules evaluated in the engine at no extra cost for the default set | B01 still met with a 200-rule set |

## M7 Revisions and tracking

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-701 | XL | Tracker: match clashes across revisions, keep ids, carry statuses | `cwtrack` passes on every profile; B07 met |
| CW-702 | L | Matching re-created elements by location, category and surviving partner | Every replaced-variant clash keeps its id |
| CW-703 | M | Resolved and reopened handling (a clash that returns gets its old id back) | Generated reopen cases (CW-1206) keep their ids |
| CW-704 | M | Tracking store on disk with history per clash | History for any clash lists every revision and status change |
| CW-705 | XL | Incremental re-check: only test what changed between revisions | B02 met with results identical to a full check |
| CW-706 | L | Change detection from model diffs (CW-105) feeding the incremental check | Re-check touches only changed elements and their neighbours |
| CW-707 | M | Moved-element tolerance: small moves keep the clash identity | 15 mm-per-revision moves never split a clash |
| CW-708 | M | Status workflow rules (who can approve, which transitions are valid) | Invalid transitions rejected with clear messages |
| CW-709 | L | Revision timeline in the viewer with clash counts per revision | Timeline counts equal truth counts on the dev profile |
| CW-710 | M | Tracking report: new, active, resolved, approved per revision | Report numbers equal the checker's expected numbers |
| CW-711 | M | Tracking under split and merged elements | Generated split/merge cases (CW-1207) follow the documented rule |
| CW-712 | S | Stable human-readable clash ids (prefix, floor, sequence) | Ids readable and unique across 10 revisions |
| CW-713 | M | Bulk status actions by filter | Actions on 10,000 clashes apply in under a second |
| CW-714 | L | Tracking across federated models updated at different times | Mixed-revision fixtures track correctly |

## M8 Parallelism and memory

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-801 | L | Work-stealing thread pool used by build, broad and narrow phases | Linear scaling to 4 threads within 15% on the full profile |
| CW-802 | L | Memory budget enforcement and accounting per subsystem | B03 met; accounting within 5% of measured RSS |
| CW-803 | M | Compact in-memory part storage (float32 positions with exact fallback) | Memory down 40% with identical results |
| CW-804 | M | Arena allocation for per-check scratch | Zero allocations in the narrow phase steady state |
| CW-805 | L | Out-of-core mode: models larger than memory processed in spatial tiles | A 4x full-profile model checks correctly within 16 GB |
| CW-806 | M | NUMA-agnostic, false-sharing-free counters and result buffers | No contention spikes on the profiler trace |
| CW-807 | M | Peak memory tracking in `cwbench` | B03 measured automatically |
| CW-808 | M | Parallel generator (CW-1203 consumer) and parallel encoder | B08 measured with the parallel path |
| CW-809 | S | Thread count flag on every tool | All tools honour `--threads` |
| CW-810 | L | Profiling harness with per-phase timings in every report | Reports break time into load, build, broad, narrow, write |

## M9 Viewer and CPU renderer

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-901 | L | Mesh streaming from the server to the viewer in compact binary | A clash neighbourhood of 200,000 triangles loads in under 500 ms |
| CW-902 | XL | CPU triangle rasteriser with depth buffer and flat shading into ImageData | Renders reference scenes pixel-exact against stored images |
| CW-903 | L | Section box and clipping planes | Clipped scenes match stored images |
| CW-904 | M | Orbit, pan and zoom camera with focus on a clash | Camera tests reproduce stored viewpoints |
| CW-905 | L | Frame budget: clash neighbourhood renders in time on CPU | B10 met (<= 40 ms per frame, measured by Playwright) |
| CW-906 | M | Transparency for context elements, highlight for clashing pair | Stored images match |
| CW-907 | L | Level of detail and frustum culling using the BVH | Full-floor view stays under 100 ms per frame |
| CW-908 | M | Time to first clash view from page load | B11 met |
| CW-909 | M | Clash list with filters by kind, status, floor, system | Filters agree with server-side queries |
| CW-910 | M | Element properties panel | Shows category, system, GUID, bounds for any picked element |
| CW-911 | L | Picking by ray against the BVH in the browser | Picks match server-side ray queries |
| CW-912 | M | Measurements: distance between two picked points or elements | Matches reference distances |
| CW-913 | M | Viewpoints saved with issues | Saved viewpoints reproduce the same image |
| CW-914 | M | Playwright suite for the viewer flows | Suite runs headless against `clearwayd` |

## M10 Server, API and workflow

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-1001 | M | Server load of any profile or `.cwm` file at startup | `/api/summary` reports the loaded model |
| CW-1002 | L | `/api/check` runs the engine on the loaded model with progress | Results equal `cwcheck` on every profile |
| CW-1003 | M | `/api/clashes` with paging, filters and sorting | Paging over 100,000 clashes is consistent |
| CW-1004 | M | `/api/mesh` for element geometry in binary | Viewer consumes it (CW-901) |
| CW-1005 | L | Projects: several models, revisions and rule sets on disk | Two projects coexist without interference |
| CW-1006 | M | Upload of `.cwm` and exchange files through the API | A 1 GB upload completes and checks |
| CW-1007 | M | Concurrent requests with a worker pool and a check queue | 20 parallel viewer sessions stay responsive during a check |
| CW-1008 | M | Status actions through the API, persisted | Actions survive a restart |
| CW-1009 | S | Health and version endpoints | Return build and rule-set digests |
| CW-1010 | M | Request timeouts and limits on body size and query cost | Oversized requests rejected with clear errors |
| CW-1011 | M | Server-sent events for check progress | Viewer progress bar follows a full check |
| CW-1012 | L | API test suite against a running server | Covers every endpoint and error path |

## M11 Benchmarks and proof

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-1101 | M | `cwbench` runs every budget end to end, not just the measurable two | All twelve budgets measured on the target machine |
| CW-1102 | M | Benchmark results file with machine description and git commit | Results reproducible from the file alone |
| CW-1103 | M | Regression gate: fail when a measured budget gets 10% worse | Gate trips on a planted slowdown |
| CW-1104 | L | Accuracy and speed reported together for every full-profile run | A run cannot claim a budget without a passing score |
| CW-1105 | M | Microbenchmarks for the narrow phase kernels | Stable to 3% across runs |
| CW-1106 | M | Scaling report over 1, 2 and 4 threads | Report generated for every budget |
| CW-1107 | S | Bench README section with how to reproduce on the target | Followed from a clean checkout |
| CW-1108 | M | Long-run soak: 100 checks in a row without memory growth | RSS flat within 2% |
| CW-1109 | M | Playwright frame-time harness for the viewer | B10 and B11 measured |
| CW-1110 | L | Full-profile dress rehearsal script: generate, export, import, check, track, render | Completes on the target within the sum of budgets |

## M12 Generator hard cases

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-1201 | L | Rotated elements: services and beams at arbitrary plan angles | Reference reproduces truth; new cases exercise edge-edge axes |
| CW-1202 | L | Sloped ducts and pipes with falls | Truth reproduced; clearance distances on slopes exact |
| CW-1203 | M | Parallel, chunked generation with identical output | Same digest at 1 and 4 threads; B08 met |
| CW-1204 | L | Curved elements: bends and elbows as chains of convex parts | Truth reproduced on bend-heavy profiles |
| CW-1205 | M | Dense plant rooms: many systems crossing within a few metres | Clash count and truth reproduced; broad phase stressed |
| CW-1206 | M | Reopened clashes: resolved in one revision, back later | Tracking truth includes reopen events |
| CW-1207 | L | Split and merged elements across revisions | Tracking truth defines expected identity; checker updated |
| CW-1208 | M | Near-miss families at 0.999 and 1.001 times the tolerance | Reference classifies every case as documented |
| CW-1209 | L | Non-convex elements delivered as single meshes (needs CW-305 or CW-306) | Truth reproduced through the non-convex path |
| CW-1210 | M | Defective geometry mode (open shells, flipped faces) for validation | Validator (CW-112) finds every defect |
| CW-1211 | M | Hospital-specific services: medical gas, sprinklers, cable ladders | New categories with clearance rules and truth |
| CW-1212 | M | Truth for clearance values in every case, not only kinds | Scorer can check values to 1e-6 |
| CW-1213 | L | A "huge" profile at 4x full for out-of-core work | Generated in under 4 minutes; counts documented |
| CW-1214 | M | Generator documentation with pictures of each plant kind | SPEC §5 diagrams for every kind |

## M13 Issue reports and export

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-1301 | L | Issue export in an open XML issue format with viewpoints and snapshots | Files open and re-import with identical issues |
| CW-1302 | M | Issue import and merge with existing tracked clashes | Imported statuses apply to the right clashes |
| CW-1303 | M | HTML clash report with plan snapshots per floor | Report renders offline in Chrome |
| CW-1304 | M | CSV and JSON exports with stable columns | Columns documented and versioned |
| CW-1305 | L | Snapshot rendering on the server with the CPU renderer | Snapshots match viewer images |
| CW-1306 | M | Clash summary matrix by category and system | Matrix totals equal clash counts |
| CW-1307 | M | Report templates with project metadata | Templates render deterministically |
| CW-1308 | S | Report digests for audit | Reports state model, rules and engine digests |
| CW-1309 | M | Per-trade issue packs (one file per discipline) | Packs partition the issues exactly |
| CW-1310 | M | Comparison report between two revisions | Lists new, resolved and changed clashes matching the tracker |

## M14 Operations and packaging

| ID | Size | Task | Done when |
|---|---|---|---|
| CW-1401 | M | Offline build on the target (CMake, no network) with one command | Clean Linux checkout builds and tests |
| CW-1402 | M | Install layout: binaries, web assets, docs | `cmake --install` produces a runnable tree |
| CW-1403 | S | Version stamping from git in every binary | `--version` prints commit and date |
| CW-1404 | M | Structured logs with levels and timings | Logs parse as JSON lines |
| CW-1405 | M | Crash-safe writes for reports and tracking store | Killed writes never leave half files |
| CW-1406 | M | Config file for server and tools | All flags settable from config |
| CW-1407 | M | Sanitizer builds (address, undefined) in the test target | Test suite clean under both |
| CW-1408 | L | Linux target validation run of every bar and budget | Results file committed from the target machine |
