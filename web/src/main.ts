import { api, type ClashRow, type PlanElement } from "./api.js";
import { drawPlan, fitView } from "./plan.js";

const revSel = document.getElementById("rev") as HTMLSelectElement;
const floorSel = document.getElementById("floor") as HTMLSelectElement;
const summaryEl = document.getElementById("summary") as HTMLElement;
const listEl = document.getElementById("clashes") as HTMLElement;
const canvas = document.getElementById("plan") as HTMLCanvasElement;
const ctx = canvas.getContext("2d")!;

let plan: PlanElement[] = [];
let clashes: ClashRow[] = [];

function option(value: number, label: string): HTMLOptionElement {
  const o = document.createElement("option");
  o.value = String(value);
  o.textContent = label;
  return o;
}

function renderList() {
  listEl.replaceChildren();
  for (const c of clashes) {
    const row = document.createElement("div");
    row.className = "clash";
    const kind = document.createElement("div");
    kind.className = `kind ${c.kind}`;
    kind.textContent = c.kind === "hard" ? `Hard, ${c.value.toFixed(1)} mm deep` : `Clearance, ${c.value.toFixed(1)} mm`;
    const ids = document.createElement("div");
    ids.className = "ids";
    ids.textContent = `${c.a.slice(0, 12)} / ${c.b.slice(0, 12)}`;
    row.append(kind, ids);
    listEl.append(row);
  }
  if (clashes.length === 0) listEl.textContent = "No clashes.";
}

function redraw() {
  const dpr = window.devicePixelRatio || 1;
  canvas.width = canvas.clientWidth * dpr;
  canvas.height = canvas.clientHeight * dpr;
  const flagged = new Set<string>();
  for (const c of clashes) {
    flagged.add(c.a);
    flagged.add(c.b);
  }
  drawPlan(ctx, plan, fitView(plan, canvas.width, canvas.height), flagged);
}

async function load() {
  const rev = Number(revSel.value || 0);
  const floor = Number(floorSel.value || 0);
  const [summary, els, list] = await Promise.all([api.summary(rev), api.plan(rev, floor), api.clashes(rev)]);
  if (floorSel.options.length === 0) {
    for (let f = 0; f < summary.floors; f++) floorSel.append(option(f, `Level ${f}`));
  }
  summaryEl.textContent = `${summary.profile} profile, ${summary.elements.toLocaleString()} elements, ${summary.triangles.toLocaleString()} triangles`;
  plan = els;
  clashes = list;
  renderList();
  redraw();
}

for (let r = 0; r < 10; r++) revSel.append(option(r, `Rev ${r}`));
revSel.addEventListener("change", () => void load());
floorSel.addEventListener("change", () => void load());
window.addEventListener("resize", redraw);
load().catch((e) => {
  summaryEl.textContent = String(e);
});
