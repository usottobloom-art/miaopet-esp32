# V8 source manifest

V8 only uses art that was downloaded as an original free package/file and has
an archived publisher page or embedded license statement. Creature bodies are
not invented by the conversion script.

## Sources used in the V8 previews

### Meca Dog

- Title: **Meca Dog**
- Author: **Blind Harpy Gamedev**
- License: **CC0 1.0**
- Page: https://opengameart.org/content/meca-dog
- Direct file: https://opengameart.org/sites/default/files/pipoca_se_coca.png
- Local original: `downloads/meca_dog.png`
- Archived page: `license_pages/meca-dog.html`
- SHA-256: `4b086a7f8181324a56bb62a4f37886ae988909181cb666085d2b28a4841928ac`
- V8 use: pet candidate and full-field home movement. Frames are selected
  from the original 68×68 grid; only fitting, 1-bit conversion, translation
  and horizontal mirroring are applied.

### Mechanical Spider

- Title: **Mechanical Spider**
- Author: **Umplix**
- License: **CC0 1.0**
- Page: https://opengameart.org/content/mechanical-spider
- Direct files:
  - https://opengameart.org/sites/default/files/mechanical_spider.png
  - https://opengameart.org/sites/default/files/mechanical_spider_death.png
- Local originals: `downloads/mechanical_spider.png`,
  `downloads/mechanical_spider_death.png`
- Archived page: `license_pages/mechanical-spider.html`
- SHA-256:
  - walk: `aa485fed325000db98aa23f77e55d6c40aab52efd15c1d1749123672e0472572`
  - death: `2ef4d6e63b8a10e6cb01bd1ded5c189a1c850a1598c82a8fce6688ec2d3604b5`
- V8 use: normal battle enemy. Walk and death use source frames; the battle
  choreography only changes position and source-frame selection.

### Sci-Fi Lab Mecha Boss + Exploding Drone

- Title: **Sci-Fi Lab Mecha Boss + Exploding Drone (1.0)**
- Commissioned artist: **aimen23b**
- Distributor: **Foozle**
- License: **CC0 1.0**
- Page: https://foozlecc.itch.io/sci-fi-lab-mecha-boss
- Local original archive:
  `downloads/Foozle_2DC0008_Sci_Fi_Lab_Mecha_Boss_Plus_Drone.zip`
- Archived page: `license_pages/foozle-sci-fi-lab-mecha-boss.html`
- Embedded license evidence:
  `extracted/foozle_mecha_boss/Foozle_2DC0008_Sci_Fi_Lab_Mecha_Boss_Plus_Drone/Readme.txt`
- SHA-256: `ad755ac11d83a99ecf2a14ef8fbcf1168abccb60f1be9a5cb129afa01fe1456d`
- V8 use: armored battle candidate and protagonist. Enter, charge, heavy
  attack, hurt, idle and death each use the matching original source sequence.

### Tiny Creatures 1.0 / T85

- Title: **Tiny Creatures 1.0**
- Author: **Clint Bellanger**; the pack notes Kenney's permission
- License: **CC0 1.0**
- Page: https://opengameart.org/node/160872
- Source manifest: `../cc0_source_v6/SOURCES.md`
- Local selected original: `../cc0_source_v6/selected_originals/T85_tile_0085.png`
- Original archive SHA-256:
  `b397566a1a0f9189dbeb1119a797e35d5985b587596b02f6631d1eacec40252d`
- V8 use: training-only small slime. It is not listed as a formal enemy.
  The preview uses source-preserving squash/stretch and translation.

## Downloaded but not selected for the minimum V8 direction

- **Sci-Fi Lab Droids** — Foozle/Baldur, CC0. Original ZIP retained as
  `downloads/Foozle_2DC0006_Science_Fiction_Labs_Droids_Pack.zip`, SHA-256
  `d3b21180c6bec2300a5cf8c73790c594958e6d61b4c4bb7cf22d70c777a8b840`.
  It remains a later non-human fallback.
- **The Robot - Free Sprite** — pzUH, CC0. Original ZIP retained as
  `downloads/RobotFree.zip`, SHA-256
  `f9ae663c870a63c11fc3c4a825d420256503e98ad3351561e79af272aa7396e0`.
  Rejected from V8 because its human silhouette repeats the issue the user
  explicitly disliked.
- **BrawlBot** — wuhu, CC0. Original ZIP retained as
  `downloads/brawlbot_package.zip`, SHA-256
  `8fca8717d15c72458da853ab730726f3243978cf2157cc5f851b425ee8136461`.
  Rejected from V8 for the same human-shaped silhouette reason.
