# Vectorator

## Branch synchronisation

- Keep `main` compatible with Wayfire 0.11 or later.
- Keep `wayfire-0.10` compatible with Wayfire 0.10 and use it to support Felkor.
- Develop initial shared features on `wayfire-0.10`.
- Make each shared change a complete logical commit on `wayfire-0.10`.
- Transfer each shared commit from `wayfire-0.10` to `main` with `git cherry-pick -x <commit>`.
- Put each Wayfire 0.11 API adaptation in a separate `fix(wayfire): ...` commit on `main`.
- Never merge `main` into `wayfire-0.10` or `wayfire-0.10` into `main`.
- Transfer shared assets, metadata, tests, and documentation only as complete logical commits by cherry-pick.
- Adapt rendering differences explicitly on the destination branch and add branch-specific tests.
- Build and test `main` against Wayfire 0.11.0 as its initial target.
- Build and test `wayfire-0.10` against Wayfire 0.10.1.
- When Felkor moves to Wayfire 0.11, develop shared features on `main`.
- After that move, keep `wayfire-0.10` maintenance-only and cherry-pick only critical fixes from `main` with `git cherry-pick -x <commit>`.

## Releasing

- Run the `Release` workflow manually with `workflow_dispatch` on `wayfire-0.10` (`.deb`, `.rpm`, Nix overlay) or `main` (Arch, Nix overlay) to verify builds before tagging.
- Tag `wayfire-0.10` as `v0.10.N` to publish a `v0.10.N` GitHub Release with Ubuntu 26.04 `.deb` packages, Fedora 44 `.rpm` packages, checksums, and a Cosign bundle.
- Tag `main` as `v0.11.N` to publish a `v0.11.N` GitHub Release with the Arch `.pkg.tar.zst` package, checksums, and a Cosign bundle.
- To publish both lines through Haberdasher, push `v0.10.N` and run `just publish` in Haberdasher to ingest APT and RPM `0.10.N`. Then push `v0.11.N` and run `just publish` to ingest Arch `0.11.N` and keep APT and RPM `0.10.N`.
- Omit `v0.10.N` for `main`-only patches so Haberdasher keeps the prior `0.10.x` APT and RPM packages and updates Arch.
- Do not export `packages` from `flake.nix` or maintain a `latest` tag. Haberdasher skips `nix.wimpys.world` for Vectorator, and NixOS users consume the repository flake via `overlays.default`.
- Use numeric patch tags only (`v0.10.N` and `v0.11.N`), with no pre-release suffix.

## Prior art

- Study [Windecor](https://gitlab.com/wayfireplugins/windecor) for typed layout, input regions, and decoration state.
- Study [Firedecor](https://github.com/mntmn/Firedecor) and [Cosmodecor](https://github.com/CosmicFusion/cosmodecor) for scene nodes, geometry, vector rendering, and caching.
- Reimplement useful ideas within Vectorator's retained Pixdecor history.
- Do not copy code, assets, metadata, or documentation from Firedecor or Cosmodecor because neither project has clear retained licence provenance.
