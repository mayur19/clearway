// Typed wrappers around clearwayd's JSON API.

export type Box = [number, number, number, number, number, number];

export interface Summary {
  profile: string;
  rev: number;
  floors: number;
  elements: number;
  triangles: number;
  planted: number;
}

export interface PlanElement {
  id: string;
  cat: string;
  box: Box;
}

export interface ClashRow {
  a: string;
  b: string;
  kind: "hard" | "clearance";
  value: number;
}

async function getJson<T>(url: string): Promise<T> {
  const res = await fetch(url);
  if (!res.ok) throw new Error(`${url}: HTTP ${res.status}`);
  return (await res.json()) as T;
}

export const api = {
  summary: (rev: number) => getJson<Summary>(`/api/summary?rev=${rev}`),
  plan: (rev: number, floor: number) =>
    getJson<{ elements: PlanElement[] }>(`/api/plan?rev=${rev}&floor=${floor}`).then((r) => r.elements),
  clashes: (rev: number) => getJson<{ clashes: ClashRow[] }>(`/api/clashes?rev=${rev}`).then((r) => r.clashes),
};
