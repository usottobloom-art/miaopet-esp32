# Ark Pixel Font attribution

The generated Chinese bitmap table in
`src/VPetLCD/ImageData/ChineseGlyphs.h` is a subset of Ark Pixel Font
12px monospaced `zh_cn`.

- Project: https://github.com/TakWolf/ark-pixel-font
- Release: `2026.07.20`
- Source asset: `ark-pixel-font-12px-monospaced-bdf-v2026.07.20.zip`
- Download SHA-256:
  `670e884eaea63537211d706c01b5b472b4018f9da9f5a5ca4604afd8b7c2665c`
- Font copyright: Copyright (c) 2021, TakWolf
- Font license: SIL Open Font License 1.1
- Generator: `tools/generate_chinese_glyphs.py`

The source BDF archive is intentionally not committed. The generated
firmware table contains only glyphs referenced by the source tree.

Six characters absent from that Ark Pixel Font release use GNU Unifont
17.0.04 as a fallback:

- Project: https://unifoundry.com/unifont/
- Source asset: `unifont-17.0.04.bdf.gz`
- Download SHA-256:
  `9a2de4826388242771121c7fe00e412523c318318b8ee38e6be6cd454e7ec802`
- Copyright (C) 1998–2026 Roman Czyborra, Paul Hardy, Qianqian Fang,
  Andrew Miller, Johnnie Weaver, David Corbett, Ælla Chiana Moskopp,
  Rebecca Bettencourt, Minseo Lee, Ho-Seok Ee, et al.
- Chosen license: SIL Open Font License 1.1
