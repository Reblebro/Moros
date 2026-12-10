# MOROS | First Light

**0.1.0-dev.1** — independent implementation, no Orbit code reused.

Moros is the future built-in game hub for Voramnia. This checkpoint is a real Linux host preview, not a native Voramnia build. It uses Python 3 and Tk; no browser wrapper, external service, or credential collection.

Run from this repository: `python3 moros.py`. On Debian/Ubuntu/Pop!_OS the system Python Tk package is `python3-tk`. Run core tests with `python3 -m unittest -v`.

## Working scope
- Original procedural deep-space visuals, ambient motion with a disable control, rounded interactive controls, library search and filters, details, favorites and recent launch requests.
- Persisted local library; duplicate-safe file imports; Steam ACF discovery and additional library folders; Heroic installed-manifest discovery.
- Steam launch requests via installed Steam client; manually imported native executable launch on explicit selection.
- Wii and other disc/ROM, APK/XAPK and IPA catalog entries; imports do not install, execute or emulate those packages.
- Manual GOG Galaxy and Rockstar file imports. No online account authentication, owned-but-not-installed catalog sync, store downloads, or Heroic launch integration yet. No fake connection status.
- Activity page reports spawned launch process status, not actual game playtime or store download progress.

## Voramnia port contract
The library data model and semantics are independent of the UI. The current host adapters depend on Python, Tk, Linux paths, and processes. Replace these with native Voramnia implementations of persistent storage, file selection and discovery, rendering and input, process launch, and eventually secure account authorization and network services. A future native port must preserve stable source IDs and library schema or supply migration. No Voramnia kernel changes are made by this checkpoint.

No credentials, personal games, or demo fixtures are included in the runtime library. Removing a record never deletes game files. Do not execute unknown imported binaries.

Validation: unit tests are supplied; execution on Voramnia and physical hardware is not claimed.
