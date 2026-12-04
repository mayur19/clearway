# Clearway specification

This file is the contract. The generator, the reference checker, the scorer and the tracking checker follow it to the letter. The engine, exchange reader and writer, tracker and viewer must follow it as well. If code and this file disagree, one of them is a bug, and the fix goes in the same change.

## 1. Units and axes

- Lengths are millimetres, stored as IEEE-754 doubles.
- The axes are right-handed with z up. The building grid runs along +x and +y from the origin.
- GUIDs are 128-bit values, written as 32 lowercase hex characters (`hi` then `lo`).

## 2. Clash rules

Two elements are tested once per pair, never against themselves.

**Hard clash.** Two elements are a hard clash when some pair of their convex parts overlaps by **strictly more than** the hard tolerance. The default tolerance is 1.0 mm.

- The overlap of two convex parts is their penetration depth: the length of the shortest translation that separates them. §3 defines it exactly.
- Touching faces have depth 0. They are not clashes.
- An element entirely inside another is a hard clash, even though no surfaces cross.

**Clearance clash.** Two elements are a clearance clash when all of these hold:
- they are not a hard clash,
- their categories have a clearance rule,
- they belong to **different systems**,
- the minimum distance between them is **strictly less than** the rule.

Distance between overlapping or touching parts is 0.

A pair is reported at most once. A hard clash takes precedence over a clearance clash.

Default clearance rules (symmetric; a pair not listed has no rule):

| Pair | Clearance |
|---|---|
| pipe – tray | 50 mm |
| duct – tray | 100 mm |
| pipe – duct | 25 mm |
| pipe – pipe | 25 mm |

`system` 0 means structure. Services carry a system number, and segments of one pipe run share it, so neighbouring segments of the same run never trigger clearance clashes.

Reported values: hard clashes report the depth (the largest over part pairs). Clearance clashes report the distance (the smallest over part pairs).

## 3. Elements and parts

- An element has a category (`slab`, `column`, `beam`, `wall`, `duct`, `pipe`, `tray`, `hanger`), a system and one or more **parts**.
- A part is a closed, convex, outward-oriented triangle mesh.
- A non-convex object is stored as several convex parts. The generator's cable tray is one example: a U-channel stored as three boxes.

**Penetration depth.** For convex parts A and B, the depth is computed over a set of candidate axes:
- every face normal of A and of B,
- every non-degenerate cross product of an edge direction of A with an edge direction of B.

On each candidate axis n, the overlap is `min(max_A − min_B, max_B − min_A)` of the projections. The depth is the minimum of these overlaps. A depth of 0 or less means the parts are apart or touching.

Using triangle edges rather than polygon edges only adds candidate axes. Every extra axis still gives an overlap at least as large as the true minimum translation, so the result is the same.

**Distance.** For convex parts that do not overlap, the distance is the minimum over all triangle pairs of the triangle–triangle distance. That is the smallest of six point–triangle distances and nine segment–segment distances.

`src/geom/convex.cpp` implements exactly this and is the reference.

Elements read from exchange files are general triangle meshes, often non-convex. Before clash testing, the importer must split them into convex parts (CW-305) or test them with an exact non-convex method that gives the same answers (CW-306).

## 4. Mesh file (`.cwm`)

All integers are little-endian. Doubles are IEEE-754 binary64.

```
file    := "CWM1" u32(version = 1) chunk* footer
chunk   := "CHNK" u32(count, 1..4096) u64(payload bytes) u64(fnv1a64 of payload) payload
payload := element{count}
element := u64 guid.hi, u64 guid.lo, u8 category, u32 system, u16 parts (1..1024), part{parts}
part    := u32 nverts (4..2^20), u32 ntris (4..2^21), f64 xyz{nverts}, u32 index{3 * ntris}
footer  := "CEND" u64(total elements) u64(fnv1a64 over the chunk checksums, in order)
```

A reader must reject all of the following:
- an unknown category,
- an index out of range,
- a non-finite coordinate,
- a checksum mismatch,
- a count mismatch,
- trailing bytes inside a chunk or after the footer,
- any truncation.

The tests flip every bit of a sample file and truncate it at every length. Every resulting file must be rejected.

## 5. Generator

### Profiles

| Profile | Floors | Bays | Plant rate | Elements (rev 0) | Triangles (rev 0) |
|---|---|---|---|---|---|
| dev | 2 | 4 × 4 | 0.5 | 629 | 16,764 |
| small | 3 | 10 × 10 | 0.2 | 5,804 | 154,256 |
| medium | 6 | 24 × 24 | 0.05 | 66,428 | 1,767,600 |
| full | 26 | 64 × 64 | 0.02 | 2,029,321 | 54,206,764 |

Every profile also gets a roof layer of slabs above its top floor.

The default seed is 20261204. A test pins the digest of the dev model and its truth.

### Determinism

Every value comes from `mixn(seed, tag, floor, bx, by, ...)` (splitmix64). Nothing comes from a running random stream. So any bay of any revision can be generated on its own, and the result equals the same bay in a full run, which a test checks.

Geometry uses only exact constants and a correctly rounded `sqrt`. The build passes `-ffp-contract=off`, so no multiply-add is fused. Together these make the output bit-identical across compilers and platforms.

### Bay template

Bays are 7,200 mm square and storeys are 4,200 mm high. Coordinates below are relative to the bay corner and floor level.

| Slot | Element | Box or prism |
|---|---|---|
| 0 | slab | x 0–7200, y 0–7200, z 0–250 |
| 1 | column | x 0–400, y 0–400, z 250–4200 |
| 2 | beam (x) | x 400–7200, y 50–350, z 3600–4200 |
| 3 | beam (y) | x 50–350, y 400–7200, z 3600–4200 |
| 4 | wall (x), present on hash bit 0 or for a pipe-through-wall plant | x 600–6600, y 3550–3650, z 250–3000 |
| 5 | wall (y), present on hash bit 1 | x 3550–3650, y 600–3400, z 250–3000 |
| 6 | duct, system 1 | x 0–7200, y 1000–1800, z 3100–3500 |
| 7 | duct, system 2 | x 0–7200, y 2400–3000, z 3150–3450 |
| 8–15 | pipes, systems 100–107 | 12-sided prisms along x, centre y 4000 + 350·i, z 3300, radius 25–75 by hash |
| 16 | tray, system 200 | U-channel of three boxes: base y 6600–7000, z 3200–3215; sides 15 mm thick up to z 3300 |
| 17–19 | hangers | 20 × 20 rods from the duct or tray top up to the slab above |

Under the default rules the template is clash-free. Many elements touch with depth exactly 0: beams on columns and slabs, columns between slabs, hangers on ducts. Those contacts must never be reported.

### Plants

A bay is planted when `hash % 10^6 < rate · 10^6`. It then receives one extra element in slot 32. That element is one of the kinds below.

| Kind | What | Expected |
|---|---|---|
| hard-duct-beam | duct box x 4800–5200, y 100–900, z 3550–3750 | hard with beam (x), depth 150 |
| hard-pipe-wall | pipe along y through wall (x), r 40 | hard with wall (x) |
| hard-thin | duct box up to z 3602 | hard with beam (x), depth 2 |
| contained | pipe r 50 entirely inside duct 1 | hard with duct 1 |
| clear-pipe-tray | pipe r 25 with 30 mm under the tray | clearance with tray, distance 30 |
| clear-edge | the same with 49 mm under the tray | clearance with tray, distance 49 |
| near-clear | the same with 60 mm under the tray | **no clash** |
| near-edge | the same with 51 mm under the tray | **no clash** |
| near-hard | duct box up to z 3600.5 (0.5 mm into the beam) | **no clash** |

The near misses are in the truth file as `near` and must not be reported.

### Revisions

There are ten revisions, 0 to 9. A planted clash is alive while `born ≤ rev < dies`. When it dies its element is removed, which is the clash being resolved. Near misses are present in every revision. Each planted clash follows one of three variants:
- **same:** nothing changes.
- **moved:** the planted element shifts 15 mm along x per revision and keeps clashing.
- **replaced:** from `replace_at` on, the planted element is re-created under a new GUID. The clash is still the same clash and keeps its truth key.

Only planted elements change between revisions.

### Reference self-check

The reference checker reproduces the planted truth exactly in every revision of `dev` and `small`, and in revision 0 of `medium`. It reports no false clashes and no near misses. `cwbars` re-runs this check every time.

## 6. Scoring a clash report

A report is a list of `(guid_a, guid_b, kind, value)`, with the pair compared order-free. Against one revision's truth, a report scores:
- **found:** the pair is in the truth with the same kind.
- **wrong kind:** the pair is in the truth with a different kind.
- **missed:** a truth pair is absent from the report.
- **false:** any other reported pair, including duplicates.

A report **passes** when:
- missed is 0,
- wrong kind is 0,
- false / reported < 1%.

Near misses that get reported count as false. The scorer also lists them separately.

## 7. Tracking across revisions

The tracker sees revisions 0 to 9 in order. For each revision it gets the clash list, the model, and the review actions for that revision. It outputs:
- the live clashes, each with a tracking id, its element pair, its kind and a status;
- the ids that were live in the previous revision and are gone now (resolved).

Rules:
- Ids are assigned when a clash is first seen and never change while it lives.
- An id is never reused for a different clash.
- A clash whose planted element was re-created (variant *replaced*) keeps its id. The tracker must recognise it by location, categories and the surviving partner, because the GUID pair has changed.
- Status values:
  - `new` in the revision a clash first appears;
  - `active` afterwards;
  - `assigned` or `approved` once set by a review action.
- An action for revision r applies to revision r's output and carries forward until changed.
- Review actions name a clash by its element pair in that revision.

The checker (`check_tracking`) verifies all of this against the truth keys. The actions come from `gen_status_actions`: a decision on roughly a third of new clashes, and approvals on roughly a fifth of later sightings.

## 8. Exchange format

Clearway reads and writes the open building-model exchange format in its plain-text encoding (ISO 10303-21 physical files, IFC4 schema subset).

**Writing.**

Categories map to these entity types:

| Category | Entity type |
|---|---|
| slab | `IfcSlab` |
| column | `IfcColumn` |
| beam | `IfcBeam` |
| wall | `IfcWall` |
| duct | `IfcDuctSegment` |
| pipe | `IfcPipeSegment` |
| tray | `IfcCableCarrierSegment` |
| hanger | `IfcMechanicalFastener` |

- Systems map to `IfcDistributionSystem` with `IfcRelAssignsToGroup`.
- Each part becomes an `IfcFacetedBrep` over an `IfcClosedShell`.
- GUIDs use the format's 22-character base-64 encoding, and the full 128 bits survive.
- Coordinates are written in the shortest decimal form that parses back to the same double.
- Entity numbering is deterministic.

**Lossless, both ways.** Two round trips must hold:
- model → text → model reproduces every element bit for bit (equal `.cwm` digests);
- Clearway-written text → model → text reproduces the same bytes.

**Reading files from elsewhere.** The reader must also cope with files produced by other tools. Entities it does not model are kept verbatim and written back unchanged (CW-208). Geometry can arrive as other representations, which are tessellated to triangles (CW-210–CW-213):
- swept solids,
- extrusions,
- boolean results,
- mapped items.

## 9. Performance budgets

`bench/budgets.json` lists every budget. A budget is met only when all of these hold:
- it was measured on the stated scale,
- on a 4-core machine (16 GB, no GPU),
- on the same run as a passing correctness check.

Everything else is reported as NOT ELIGIBLE. The reference checker is single-threaded and sweeps on one axis. On the development machine it took 1.8 s on medium and 275 s on full (2,029,321 elements, 986 clashes, all found, none false, about 1.9 GB of memory). It is there to be right, not fast.

## 10. Viewer and API

`clearwayd` serves `web/` and a JSON API on 127.0.0.1:

| Endpoint | What it returns |
|---|---|
| `GET /api/summary?rev=` | counts for the dev profile |
| `GET /api/plan?rev=&floor=` | element boxes for one floor |
| `GET /api/clashes?rev=` | reference clashes for the dev profile |
| `GET /api/check` | engine-backed check of any profile (501 until CW-1002) |

The viewer has a plan view today. The 3D clash view is a CPU software renderer (milestone M9), because the target machine has no GPU.
