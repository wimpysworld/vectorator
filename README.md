<p align="center">
  <img src="pages/icon.svg" alt="Vectorator icon" width="96" height="96">
</p>

# Vectorator

Vectorator is a configurable vector window decorator plugin for [Wayfire](https://wayfire.org). It draws scale-aware SVG window controls, HiDPI-sharp titlebar text, rounded floating corners, and square maximised frames.

## Highlights

- **Scale-aware SVG window controls:** Bundled Catppuccin Mocha controls cover every active, inactive, hover, and pressed state. Custom SVG masks recolour to your palette, and missing files fall back to procedural drawing.
- **HiDPI-sharp geometry and titlebar text:** Logical pixel sizes stay constant across output scales. Cairo renders at the device scale, and Pango centres and ellipsises long titles.
- **Smart tiling and CSD shading:** Floating windows use rounded corners and maximised frames use square corners. Partially tiled windows keep resize handles, shaded client-side decoration (CSD) windows keep their top shadow offset, and translucent windows cut out the content region.
- **Wayfire Config Manager integration:** Vectorator installs `vectorator.xml` and `plugin-vectorator.svg` under **Effects** in Wayfire Config Manager (WCM) with live-reloaded options.

## Install

| | Platform | Repository |
| :-: | --- | --- |
| <img src="https://apt.wimpys.world/logo.svg" width="32" height="32" alt=""> | Debian and Ubuntu | [apt.wimpys.world](https://apt.wimpys.world/#vectorator) |
| <img src="https://rpm.wimpys.world/logo.svg" width="32" height="32" alt=""> | Fedora and openSUSE | [rpm.wimpys.world](https://rpm.wimpys.world/#vectorator) |
| <img src="https://pkg.wimpys.world/logo.svg" width="32" height="32" alt=""> | Arch Linux | [pkg.wimpys.world](https://pkg.wimpys.world/#vectorator) |

Each repository is signed, and its page gives the setup steps and keeps Vectorator up to date.

Packages target Ubuntu 26.04 LTS (Wayfire `0.10`), Fedora 44 (Wayfire `0.10`), and Arch Linux (Wayfire `0.11`). For NixOS (flake overlay) or source builds, see [Installation and branches](https://github.com/wimpysworld/vectorator/wiki/Installation-and-Branches).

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
