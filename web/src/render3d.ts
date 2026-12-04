// CPU software renderer for the 3D clash view. The target machine has no
// GPU, so this rasterises triangles itself into an ImageData buffer: depth
// buffer, flat shading, section box, transparency for context elements.
// See docs/TASKS.md milestone M9.

export interface Camera {
  eye: [number, number, number];
  target: [number, number, number];
  fovDeg: number;
}

export class SoftwareRenderer {
  constructor(private readonly ctx: CanvasRenderingContext2D) {}

  setMesh(_positions: Float64Array, _indices: Uint32Array): void {
    throw new Error("not implemented: mesh upload for the CPU renderer (CW-901)");
  }

  render(_camera: Camera): void {
    void this.ctx;
    throw new Error("not implemented: CPU triangle rasteriser (CW-902)");
  }
}
