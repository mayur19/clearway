// Top-down plan of one floor: every element drawn as its bounding box,
// coloured by category, with clashing elements outlined.

import type { PlanElement } from "./api.js";

const COLOURS: Record<string, string> = {
  slab: "#eef0f4",
  column: "#5b6475",
  beam: "#8a93a6",
  wall: "#b9a58a",
  duct: "#7fb3d5",
  pipe: "#3f8f6b",
  tray: "#c9b03a",
  hanger: "#999999",
};

export interface PlanView {
  scale: number;
  ox: number;
  oy: number;
}

export function fitView(els: PlanElement[], w: number, h: number): PlanView {
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const e of els) {
    minX = Math.min(minX, e.box[0]);
    minY = Math.min(minY, e.box[1]);
    maxX = Math.max(maxX, e.box[3]);
    maxY = Math.max(maxY, e.box[4]);
  }
  if (!isFinite(minX)) return { scale: 1, ox: 0, oy: 0 };
  const pad = 24;
  const scale = Math.min((w - 2 * pad) / (maxX - minX), (h - 2 * pad) / (maxY - minY));
  return { scale, ox: pad - minX * scale, oy: pad - minY * scale };
}

export function drawPlan(ctx: CanvasRenderingContext2D, els: PlanElement[], view: PlanView, flagged: Set<string>) {
  ctx.clearRect(0, 0, ctx.canvas.width, ctx.canvas.height);
  // Draw low things first so services sit on top of the slab.
  const sorted = [...els].sort((a, b) => a.box[5] - b.box[5]);
  for (const e of sorted) {
    const x = e.box[0] * view.scale + view.ox;
    const y = e.box[1] * view.scale + view.oy;
    const w = Math.max(1, (e.box[3] - e.box[0]) * view.scale);
    const h = Math.max(1, (e.box[4] - e.box[1]) * view.scale);
    ctx.fillStyle = COLOURS[e.cat] ?? "#cccccc";
    ctx.fillRect(x, y, w, h);
    if (flagged.has(e.id)) {
      ctx.strokeStyle = "#c8372d";
      ctx.lineWidth = 2;
      ctx.strokeRect(x - 1, y - 1, w + 2, h + 2);
    }
  }
}
