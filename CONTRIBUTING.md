# Contributing

## Before opening a change

- Keep hardware-specific values in a documented board/configuration layer.
- Pin dependency versions; do not use `latest` in a release build.
- Add or update a native test for pure game-rule changes.
- Do not submit real-device Flash, NVS, coredumps, logs or proprietary
  firmware.
- New art must include an auditable source, author, license and source hash.
- Brand-specific characters or extracted commercial data are not accepted in
  the public portfolio branch.

## Local checks

```sh
./scripts/run_native_tests.sh
SOURCE_DATE_EPOCH=1767225600 XIAOMIAO_BUILD_TZ_MINUTES=480 \
  .venv/bin/pio run -d firmware -e xiaomiao
git diff --check
```

## Commit style

Use concise, imperative commit subjects and keep code, generated assets and
release notes in separate commits when practical.
