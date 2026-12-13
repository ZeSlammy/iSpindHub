# Releasing

1. Merge your work into `master`.
2. Tag and push (version = `x.y.z`, no `v` prefix):
   ```
   git tag 0.1.0
   git push origin 0.1.0
   ```
3. The **Build & Release** GitHub Action builds every PlatformIO environment and creates the
   GitHub release with:
   - `<env>_fw.bin` — firmware, one per screen type (flash at `0x0`)
   - `littlefs.bin` — web UI/filesystem image, same for all screens (flash at `0x100000`)
   - `cyd_fw.bin` / `cyd_littlefs.bin` — ESP32 Cheap Yellow Display (flash at `0x0` / `0x1F0000`)
   - `SHA256SUMS.txt`

The tag is injected as the firmware version (`scripts/version.py`), so there is nothing to edit in
`platformio.ini`. Pushes/PRs run the same build (no release) to catch broken environments early.
Local builds report version `0.0.0` unless `ISPINDHUB_VERSION` is set.
