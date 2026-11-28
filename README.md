<!-- tailor:social-header:start -->
<p align="center">
  <a href="https://vectorator.wimpys.world"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/hero-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/hero-light.svg" alt="Vectorator"></picture></a>
</p>
<!-- tailor:social-header:end -->

<!-- tailor:social-links:start -->
<p align="center">
  <a href="https://bsky.app/profile/wimpys.world"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/link-bluesky-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/link-bluesky-light.svg" alt="Bluesky"></picture></a>
  <a href="https://wimpysworld.social/@martin"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/link-mastodon-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/link-mastodon-light.svg" alt="Mastodon"></picture></a>
  <a href="https://linkedin.com/in/martinwimpress"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/link-linkedin-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/link-linkedin-light.svg" alt="LinkedIn"></picture></a>
</p>
<!-- tailor:social-links:end -->

<!-- tailor:social-community:start -->
<p align="center">
  <a href="https://discord.com/invite/vUsydfP"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/community-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/community-light.svg" alt="Discord community"></picture></a>
</p>
<!-- tailor:social-community:end -->

Vectorator is a configurable vector window decorator plugin for [Wayfire](https://wayfire.org). It draws scale-aware SVG window controls, HiDPI-sharp titlebar text, rounded floating corners, and square maximised frames.

## Features

- **Scale-aware SVG window controls:** Bundled Catppuccin Mocha controls cover every active, inactive, hover, and pressed state. Custom SVG masks recolour to your palette, and missing files fall back to procedural drawing.
- **HiDPI-sharp geometry and titlebar text:** Logical pixel sizes stay constant across output scales. Cairo renders at the device scale, and Pango centres and ellipsises long titles.
- **Smart tiling and CSD shading:** Floating windows use rounded corners and maximised frames use square corners. Partially tiled windows keep resize handles, shaded client-side decoration (CSD) windows keep their top shadow offset, and translucent windows cut out the content region.
- **Wayfire Config Manager integration:** Vectorator installs `vectorator.xml` and `plugin-vectorator.svg` under **Effects** in Wayfire Config Manager (WCM) with live-reloaded options.

<!-- tailor:social-stats:start -->
<p align="center">
  <a href="https://github.com/wimpysworld/vectorator/pulse"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/stats-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/stats-light.svg" alt="Vectorator statistics"></picture></a>
</p>
<!-- tailor:social-stats:end -->

## Install

First-party signed package repositories are published for Linux through [wimpys.world](https://wimpys.world/). Choose your platform below for setup instructions and automatic updates.

<!-- tailor:social-packages:start -->
<p align="center">
  <a href="https://apt.wimpys.world/#vectorator"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/pkg-apt-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/pkg-apt-light.svg" alt="Debian and Ubuntu"></picture></a>
  <a href="https://rpm.wimpys.world/#vectorator"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/pkg-rpm-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/pkg-rpm-light.svg" alt="Fedora and openSUSE"></picture></a>
  <a href="https://pkg.wimpys.world/#vectorator"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/pkg-pkg-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/pkg-pkg-light.svg" alt="Arch Linux"></picture></a>
</p>
<!-- tailor:social-packages:end -->

Packages target Ubuntu 26.04 LTS (Wayfire `0.10`), Fedora 44 (Wayfire `0.10`), and Arch Linux (Wayfire `0.11`).

<details>
<summary><strong>NixOS (flake overlay) and source builds</strong> - install via flake overlay or build with Meson</summary>

Vectorator exposes `overlays.default` in its repository flake instead of publishing to `nix.wimpys.world`. For NixOS flake overlay setup, `main` and `wayfire-0.10` branch compatibility, and Meson build steps, see [Installation and branches](https://github.com/wimpysworld/vectorator/wiki/Installation-and-Branches).

</details>

<!-- tailor:social-sponsors:start -->
<p align="center">
  <a href="https://github.com/sponsors/flexiondotorg"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/sponsors-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/sponsors-light.svg" alt="Vectorator sponsors"></picture></a>
</p>
<!-- tailor:social-sponsors:end -->

## Configure

Disable other decorators such as `decoration` or `pixdecor`, add `vectorator` to `wayfire.ini`, and restart Wayfire:

```ini
[core]
plugins = command move resize vectorator

[vectorator]
title_height = 0
button_size = 0
rounded_corner_radius = 5
```

Change sizes, colours, SVG masks, and shading live under **Effects** > **Vectorator** in WCM, and enable Wayfire's external `winshadows` plugin when you want window drop shadows.

## Documentation

- [Installation and branches](https://github.com/wimpysworld/vectorator/wiki/Installation-and-Branches): signed package repositories, `main` and `wayfire-0.10` compatibility matrix, NixOS flake overlay, and source builds.
- [Configuration](https://github.com/wimpysworld/vectorator/wiki/Configuration): complete `[vectorator]` option reference, logical sizing rules, HiDPI behaviour, and tiling notes.
- [Button themes and SVG masks](https://github.com/wimpysworld/vectorator/wiki/Button-Themes-and-SVG-Masks): bundled Catppuccin Mocha states and palette, custom alpha-mask recolouring, and procedural fallbacks.
- [Migrating from Pixdecor](https://github.com/wimpysworld/vectorator/wiki/Migrating-from-Pixdecor): moving `[pixdecor]` to `[vectorator]`, removed effect and shadow keys, and pairing with `winshadows`.
- [Vectorator website](https://vectorator.wimpys.world): project overview and showcase.

## Licence and credit

Vectorator is a fork of [Pixdecor](https://github.com/soreau/pixdecor) by Scott Moreau, which also credits Ilia Bozhinov and Andrew Pliatsikas. Vectorator keeps Pixdecor's [MIT licence](LICENSE).

<!-- tailor:social-stars:start -->
<p align="center">
  <a href="https://github.com/wimpysworld/vectorator"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/stars-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/stars-light.svg" alt="Vectorator star history"></picture></a>
</p>
<!-- tailor:social-stars:end -->

<!-- tailor:social-contributors:start -->
<p align="center">
  <a href="https://github.com/wimpysworld/vectorator/graphs/contributors"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/contributors-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/contributors-light.svg" alt="Vectorator contributors"></picture></a>
</p>
<!-- tailor:social-contributors:end -->

<!-- tailor:social-footer:start -->
<p align="center">
  <a href="https://tailor.wimpys.world"><picture><source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/footer-dark.svg"><img src="https://raw.githubusercontent.com/wimpysworld/vectorator/social-assets/footer-light.svg" alt="Fitted by Tailor"></picture></a>
</p>
<!-- tailor:social-footer:end -->
