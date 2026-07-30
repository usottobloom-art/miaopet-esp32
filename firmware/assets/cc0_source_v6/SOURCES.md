# V6 CC0 monster source manifest

Only the two downloaded packages below are used in the V6 preview. Both the
publisher page and the license/credits file inside each downloaded archive
explicitly state CC0. No animation character or non-CC0 pixel art is included.

## OGA50

- Title: **50+ Monsters Pack 2D**
- Author: **isaiah658**. Monsters #26 and #47 are modified from CC0 designs by
  **j0j0n4th4n**; the source credits state both originals and modifications are
  CC0. V6 uses #47 and records this secondary author here.
- License: **CC0 1.0**
- Page: https://opengameart.org/content/50-monsters-pack-2d
- Direct archive: https://opengameart.org/sites/default/files/50_monsters_pack_2d_version_1.0_0.zip
- Downloaded file: `downloads/50_monsters_pack_2d_version_1.0_0.zip`
- SHA-256: `e8d5be4b415095623a828f784a1ef83825ea1cb8fe1f94c7dba4c6016955fea3`
- Embedded license evidence: `extracted/oga50/50+ Monsters Pack 2D/Credits.txt`
- Selected original IDs: #5, #11, #14, #18, #33, #34, #42, #45, #47, #49,
  #55, #56 (the actual V6 sheet uses the 12 paths listed by the conversion
  script).

## TINY

- Title: **Tiny Creatures 1.0**
- Author: **Clint Bellanger**; expansion made with Kenney's permission.
- License: **Creative Commons Zero (CC0 1.0)**
- Page: https://opengameart.org/node/160872
- Direct archive: https://opengameart.org/sites/default/files/tiny-creatures.zip
- Downloaded file: `downloads/tiny-creatures.zip`
- SHA-256: `b397566a1a0f9189dbeb1119a797e35d5985b587596b02f6631d1eacec40252d`
- Embedded license evidence: `extracted/tiny/tiny-creatures/License.txt`
- Selected originals: `tile_0084`, `tile_0085`, `tile_0139`, `tile_0150`.

## Conversion parameters

- Transparent-alpha crop, threshold `alpha >= 48`.
- Proportional fit within a 24x20 cell with one-pixel target margin.
- 64x64 art: LANCZOS downsample; 16x16 art: nearest-neighbour scale.
- Tonal A: black when visible and luminance `< 205`.
- Contour B: one-pixel alpha boundary plus visible interior luminance `< 92`.
- No body parts are drawn or replaced by the converter.
