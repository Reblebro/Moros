# MOROS | Constellation

**0.1.0-dev.6** — independent implementation, no Orbit code reused.

Moros is the future built-in game hub for Voramnia. This checkpoint is a real Linux host preview, not a native Voramnia build. It uses Python 3 and Tk; no browser wrapper or stored credentials. Optional Steam catalog retrieval contacts Steam directly.

Run from this repository: `python3 moros.py`. On Debian/Ubuntu/Pop!_OS the system Python Tk package is `python3-tk`. Run core tests with `python3 -m unittest -v`.

## Working scope
- Original procedural deep-space visuals, ambient motion with a disable control, rounded interactive controls, library search and filters, details, favorites and recent launch requests.
- Persisted local library; duplicate-safe file imports; Steam ACF discovery and additional library folders; Heroic installed-manifest discovery.
- Steam launch requests via installed Steam client; manually imported native executable launch on explicit selection.
- Wii and other disc/ROM, APK/XAPK and IPA catalog entries; imports do not install, execute or emulate those packages.
- Manual GOG Galaxy and Rockstar file imports. Steam owned-game catalog sync is opt-in via SteamID64 and a Steam Web API key, using the official GetOwnedGames endpoint. Keys are not persisted; access depends on Steam visibility and permissions. Sync is additive and does not remove games. No OAuth sign-in or store downloads yet; known Heroic runners use delegated launches. No fake connection status.
- Activity page reports spawned launch process status, not actual game playtime or store download progress.

## Voramnia port contract
The library data model and semantics are independent of the UI. The current host adapters depend on Python, Tk, Linux paths, and processes. Replace these with native Voramnia implementations of persistent storage, file selection and discovery, rendering and input, process launch, and eventually secure account authorization and network services. A future native port must preserve stable source IDs and library schema or supply migration. No Voramnia kernel changes are made by this checkpoint.

No stored credentials, personal games, or demo fixtures are included in the runtime library. Removing a record never deletes game files. Do not execute unknown imported binaries.

Validation: unit tests are supplied; execution on Voramnia and physical hardware is not claimed.

Second Light adds recursive archive discovery (no execution), an owned/remote filter, standalone Legendary manifest discovery, asynchronous Steam catalog retrieval, and offline catalog parsing tests. Steam API documentation: https://partner.steamgames.com/doc/webapi/IPlayerService . Heroic layout: https://github.com/Heroic-Games-Launcher/HeroicGamesLauncher/wiki/Troubleshooting .

## Constellation
Heroic launches are delegated through its upstream `heroic://launch?appName=...&runner=...` protocol for known runner manifests. GOG metadata discovery reads `goggame-<id>.info` within a user-selected directory. GOG and Rockstar accept a user-provided CSV with `title` and optional `id` columns; this is an offline catalog, not account authentication. Library cards are paginated in groups of 24 (no game-count cap), with source filtering, deterministic space artwork, favorites, custom display names, and persisted reduced-motion settings. Native C module in `native/` is a freestanding building block, not yet integrated with a Voramnia kernel or GUI. Actual third-party launches require the installed client and owner verification.

## Constellation refinement (dev.4)
Steam cards use existing local cover images when Pillow is installed (`python3-pil.imagetk` on Pop!_OS); otherwise procedural space artwork remains. Scans run in a worker thread and merge their results on the UI thread. Search input is debounced. `python3 build_preview.py` packages a runnable Linux-host `.pyz` and SHA-256 checksum. CI attaches these to successful runs. The archive requires Python 3 with Tk; optional Pillow improves cover art. Neither a standalone native executable nor a Voramnia release is claimed.

## Appearance controls (dev.5)
Settings persist card art height (88/116/172/220 px), preferred columns (auto or 1–4, clamped to available space), page size (12/24/48), cached cover art, card quick actions and ambient motion. Reset restores defaults without changing the library. `assets/moros.svg` is a scalable 512-unit desktop icon master for future native shell registration; it is not a Voramnia desktop installation or an assertion of Voramnia's existing icon size. The current Tk layout uses pixel-based canvas dimensions.

## Native first (dev.6)
Moros now includes a freestanding graphical frontend, native view state, mouse and keyboard handling, typed launch requests, library search/filters, emulation view and session density settings. `native/stage_voramnia.py` stages it into the exact publicly available Lilly desktop review checkpoint, with a real desktop top-bar entry and F8 shortcut, without changing saved desktop icon records. The built-in frontend is independent of Python/Tk; the Linux preview is retained for compatibility testing. Native catalog data is host-owned; the review adapter starts empty because Voramnia has no live game catalog, file browser, account service or executable runtime in that baseline. No native launch or network capability is implied. Staging is for SOQA review only, not a production OS update.

Native guest acceptance is also defined in `native/boot_voramnia.py`. Successful CI attaches the actual Voramnia guest screenshots and serial receipts, distinct from Tk host screenshots.

## Genesis: native library ownership
The native C catalog now owns validated copies of game metadata using caller-supplied storage, deduplicates by source and stable ID, retains favorites across repeated discovery, classifies Wii, console, Android and iOS archives, supports metadata-only removal, and exposes real source counts. The review kernel binds an initially empty native catalog, with a 256-record early-boot allocation. No native file browser or account authentication exists yet; this is a service boundary ready for Voramnia providers, not live store integration. Linux preview remains legacy and is not the product runtime.

## Native visual parity checkpoint
The native UI is the product of record. Responsive game cards, compact list, column selection, cosmic artwork, expansive window mode, and request activity now run entirely through Voramnia's own painter and input callbacks. Native settings remain session-only. Downloads are explicitly unavailable until the OS provides that service. The test suite captures a 2560x1440 framebuffer reference with synthetic catalog records, separately from actual guest boot evidence. No production source or user data is imported.

## Native preference persistence review
Moros now has a freestanding dual-slot preference journal for density, columns, artwork and window size. Explicit F2 saving and reload are wired into the disposable Voramnia VM review build. The ordinary storage-disabled build remains unchanged in its disk permissions. Production persistence awaits Lilly's storage allocation review. CI exercises two isolated cold boots and checks unrelated disk bytes remain unchanged.

## Native library persistence candidate
A freestanding versioned, dual-bank game catalog snapshot now supports durable metadata, source IDs, platform hints and favorites, with rollback after damaged snapshots and no silent truncation. The disposable VM integration loads metadata at startup and saves explicitly with F2. Physical storage remains disabled; the provisional VM allocation requires SOQA review. No real filesystem provider, store login, or executable runtime is supplied by this change.

## Native game management checkpoint
Import, game details and confirmation-only metadata removal are implemented in the canonical C interface. The import provider contract requires current file-service verification before catalog registration; the review guest has no provider and says so. Tests exercise both missing-service behavior and explicit synthetic provider acceptance. Removing a record never deletes game files.

## Appearance Studio
Eight full appearance presets (Cosmic, Bare Bones, Void, Aurora, Blueprint, Porcelain, Ember, Monolith), six independently mixable chunks, lockable shuffle, live draft and unsaved-draft confirmation. Open from Settings with F10. Native C only; saved appearance extends the backward-compatible preference record. The storage-enabled VM is still review-only.

## Personal appearance profiles
Six named, reusable appearance slots with native swatch previews, load, explicit store/replace and confirmed delete. F11 in Settings opens the manager; F2 persists the entire profile bank together with active appearance on the review VM. No new disk sectors or Linux dependencies.

## Custom accent colors
Enter six RGB hex digits in Settings > Custom Accent (F9), preview a swatch and apply or reset. Active appearance and each saved profile retain their chosen accent. Native journal layout grows only within existing reserved bytes.

## Adaptive cards and performance
Exact pixel geometry with screen-fit limits, persistent profile dimensions, procedural destination-resolution artwork, linear-time planet edges, adaptive star budgets, and window-region redraw. Native external cover-art decoding/provider integration is still pending.

Native decoded cover artwork support now includes aspect-preserving fit, area-filtered downsizing, bilinear enlargement and clipped framebuffer row output. The provider must supply decoded cached pixels; production filesystem/store art providers remain pending.

## Control Center
35 real settings across eight categories, in a single native descriptor-driven surface. Global behavior is independent of appearance profiles. Draft/apply/discard, contextual descriptions, configurable artwork and page budgets, input, privacy and diagnostics. Existing storage journal and no added runtime dependencies. Open All Settings from Settings (Down).

## Densify
Compact settings window, responsive two-column controls and larger QHD game title typography.

Approved icon intake is optional at review build time. Only owner-supplied exact files are accepted; source hashes are recorded. Until actual originals are available, review screenshots must be identified as placeholder desktop assets.

Native QHD/UHD layouts and actual 3840x2160 framebuffer witnesses, larger artwork, legible controls and compact responsive settings. The OS must provide the corresponding framebuffer mode; no low-resolution screenshot is upscaled.

Ultra refinement adds card-level damage, native switches, centered labels and ellipsis truncation.
