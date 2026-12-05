# PowerVR2 feature survey (phase 2, milestone 3)

Which parts of the PowerVR2 the game actually uses, measured over the attract mode plus a
scripted match (`input2.txt`, 12,100 frames). This is the scope of the project's own renderer
(`core/vnba/render/vnba_gl.cpp`): anything not listed here is not implemented.

Run it with `VNBA_PVR_SURVEY=<file>` (any build): every decoded display list is counted per
polygon key and the totals are written to the file on exit (`core/vnba/render/vnba_pvr_survey.cpp`).

## Results

| Feature | Use |
|---|---|
| Lists | opaque, translucent; **no punch-through** |
| Translucent sorting | always auto-sorted (per pixel) |
| Blending | opaque ONE/ZERO; translucent SRC_ALPHA / INV_SRC_ALPHA only |
| Depth test | "greater" (mode 4); "always" (mode 7) for the background plane |
| Culling | modes 0–3 |
| Texture formats | 1555, 565, 4444; 8-bit palette (rare, translucent); VQ; mipmaps; a few stride / non-twiddled |
| Filtering | bilinear mostly, some point |
| UV mode | clamp or repeat; no flip |
| Shading | modulate (1), modulate-alpha (3); offset colour |
| Fog | look-up table (0) or none (2); density 0x800a |
| Modifier volumes | opaque list only (~127 volumes, ~523 triangles per frame), shared with the translucent list (`mv_op_tr_shared`) |
| Render to texture | 256×128, 565, in ~100 frames |
| Two-volume polygons, bump maps | not used |

## Validation of the own renderer

`VNBA_RENDERER=own` against Flycast's per-pixel OpenGL renderer
(`reicast_alpha_sorting=per-pixel (accurate)`, 64 layers), same snapshot and input script, 640×480:

* RAM hashes identical every frame (the renderer does not change the emulation) and the display
  lists identical render by render (`VNBA_RENDER_TRACE=1`).
* Pictures: see `STATUS.es.md` for the latest PSNR table (identical or ≥ 87 dB with no pixel
  off by more than 48 at the sampled frames).

The renderer's input is the project's own as well (milestone 3, second part): TA parser
(`vnba_ta.cpp`), texture decoding and cache (`vnba_tex.cpp`) and TA-to-screen transform
(`vnba_view.cpp`). With `VNBA_TA_VERIFY=1` / `VNBA_TEX_VERIFY=1` Flycast's versions run alongside:
over the 12,100-frame session, 11,000 renders decoded identically and 34.8 million texture
lookups gave identical pixels; matrices and clips also match in widescreen at 2x.

What made the difference while matching Flycast:

* Screen-space rasterisation: emitting `w = 1/z` as clip w makes OpenGL clip or flip geometry
  close to the camera; the hardware has no clipping, so positions go out with w = 1 and the
  attributes are perspective-corrected by hand.
* Depth precision: z/maxZ in a 24-bit buffer is not enough (players lost to the translucent
  floor); z/maxZ in a float buffer with clip control 0..1 keeps full relative precision and the
  hardware's comparisons unmirrored.
* The opaque list's modifier volumes also shadow translucent fragments (the court's floor).
* 8-bit palette textures are filtered bilinearly (four look-ups), as Flycast does.
