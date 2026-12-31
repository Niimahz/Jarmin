# Jarmin 4.07 — Minimum Non-Destructive Physical Verification Procedure

Target: 2013 Chrysler Town & Country, Uconnect 430N RHB, HWID 1420,
**stock CPU0 `50.00.07` + Garmin `4.07` only**. This procedure is read-mostly
and uses the sidecar trial/recovery path; it must not rewrite stock CPU0/GCD
unless a restore is explicitly required. Every step records evidence; stop on
any mismatch and do not call the build install-ready.

## 0. Safety preconditions

1. Confirm on the radio service/about screen and photograph it: `Uconnect 430N
   RHB`, HWID `1420`, CPU0 `50.00.07`, Garmin `4.07` (not `50.01.01`/`5.11`).
2. Before touching flash, record current stock behavior: normal OEM boot,
   radio, Bluetooth, rear camera and USB enumeration.
3. Use only a lab bundle (`LAB BUILD — NOT INSTALL-READY`) whose SHA-256,
   `manifest.json`, `VERSION` commit and `SHA256SUMS` were checked on a
   computer. Record the exact file hashes.
4. Have the board provider's **documented real** layout/geometry
   (`erase_size`, `write_size`, Jarmin slot, record offset/size >=
   `2*erase_size`, stock CPU0/GCD regions) and flash callbacks ready. Do not
   guess any address or geometry.
5. Copy only the `.jrm` file to a FAT32 USB root as
   `jarmin-install-50.00.07.jrm`; keep `manifest.json`, `SHA256SUMS` and
   `VERSION` beside it for inspection. Confirm the provider's `backup_path`
   resolves `<backup_path>.jrm` to that file.
6. Apple identity files are optional for boot. Place `certificate.p7b` and
   `identity.pk8` only if available; missing files must leave OEM boot intact.

## 1. Read-only checks (no flash write)

1. Run `jr_assembly407_install_check` / `VERIFY PACKAGE` on the asset.
   Expected: `ready` in check result, package identity `407/500007`, exact
   package size, three payload CRCs valid. The screen wording is `FILE
   VERIFIED`, not install-ready. Record result, time, event log and
   `<backup_path>.install` report via `EXPORT REPORT`.
2. If Apple files are absent or deliberately removed, boot and verify OEM
   display/USB/rear-camera behavior remains; call
   `jr_assembly407_identity_probe` and record `configured=1`, `loaded=0`,
   `error=ERR_KEY_MISSING`, with no CarPlay session started. With valid files,
   record `loaded=1`, `protocol_major=3`, certificate length. Probe must not
   change USB role, display ownership or OEM stage.
3. Run `jr_install407_init`, `jr_install407_load_package` (with the exact file
   size limit) and `jr_install407_validate_stock` using the real provider
   layout. Expected: init OK, package loads with exact-size/version/CRC checks,
   current stock CRCs match the bundle. Record any error `-30..-39`.
4. Run `jr_install407_boot_select` **without writing**: read current record,
   confirm it reports the existing stock state (or rescue if stock is
   unverified), never an unverified stock as bootable. Record returned slot,
   record sequence and record state.

## 2. Non-destructive recovery pre-check

1. Exercise `jr_install407_recover_stock(&d, 0)` (`restore_images=0`). This
   writes the redundant rescue/stock record path but does **not** rewrite stock
   CPU0/GCD blobs. Confirm stock CRCs remain identical before/after.
2. Capture the record state and confirm after a restart that `boot_select`
   selects validated stock. Record both record copies' behavior if provider
   supports read access.
3. If stock CRCs are already invalid, stop; do not proceed to trial install
   until the cause is understood and a verified restore is approved.

## 3. Minimal trial install (only after sections 1–2 pass)

1. Run `jr_install407_install` with the verified bundle. Only the Jarmin slot
   and redundant trial record may change; stock CPU0/GCD CRCs must remain
   unchanged. Record pre/post stock CRCs and event log.
2. Restart and run `jr_install407_boot_select`. Expected: Jarmin trial selected
   while `boot_attempts < 3`; Jarmin code reaches its documented entry hook.
   Capture the actual entry marker/result and verify it against the documented
   boot contract. If boot is not healthy, do not confirm.
3. If healthy, record genuine runtime health evidence and confirm with
   `jr_install407_report_runtime` + `jr_install407_confirm` or
   `jr_install407_confirm_runtime`. Evidence must be bound to the current
   installation and trial (`installation_id` and `trial_id` from the selected
   record), the current trial (`record_sequence` and `boot_attempts`), the
   running build (`jarmin_crc32`, `jarmin_size`, load address, entry,
   `header_crc32`) and successful runtime initialization (`initialized=1`,
   `health_result=0`). The old metadata-only `jr_install407_confirm` without a
   runtime report must fail; do not record confirmation unless the running
   image itself reports healthy initialization. Record the evidence. If
   unhealthy or uncertain, allow trial-limit fallback or run
   `recover_stock(&d, 0)`; record the resulting slot.
4. Restart again and confirm confirmed-Jarmin selection, then return to stock
   with `recover_stock(&d, 0)` and verify stock boot and OEM functions.

## 4. Evidence to attach

- Version/about screen photo with HWID/CPU0/Garmin; stock boot photo/log.
- Bundle file names, sizes, SHA-256 of `.jrm`, `manifest.json`, `VERSION`,
  `SHA256SUMS` and commit SHA.
- Read-only check result (`ready`/`FILE VERIFIED`), report file, identity probe
  output, stock CRCs before/after, record state/sequence before/after.
- For any failure: step, expected vs observed, code, event log, timestamps,
  artifacts and SHA-256.
- Keep the 17-item physical checklist in `Jarmin-Install-Guide-FA.md` and the
  10 E2E stages in `Jarmin-RHB-CarPlay-E2E-FA.md` as separate evidence sets;
  this procedure does not replace either one, and CarPlay/display/audio/mic
  stages remain unverified until actually measured.
