# Vectorator

Vectorator is a configurable vector window decorator plugin for [Wayfire](https://wayfire.org). It renders scale-aware SVG window controls, HiDPI-sharp titlebar text, rounded floating corners, and square maximised frames.

## Branch compatibility

Choose the branch that matches your installed Wayfire version.

| Branch | Wayfire version | Notes |
| --- | --- | --- |
| `main` | Wayfire 0.11.0 or later | Requires `glm`, installs `plugin-vectorator.svg` via `wayfire.pc` `icondir`, adds `button_layout` and multi-mode `titlebar`. |
| `wayfire-0.10` | Wayfire 0.10.1 | Tracks Wayfire 0.10, installs `plugin-vectorator.svg` to `<datadir>/wcm/icons`, uses boolean `titlebar`. |

## Quick install

Build with Meson and Ninja using the same `--prefix` as Wayfire:

```console
git clone https://github.com/wimpysworld/vectorator.git
cd vectorator
# For Wayfire 0.10.1, switch branches first:
# git checkout wayfire-0.10
meson setup build --prefix=/usr
ninja -C build
sudo ninja -C build install
```

Installation places `libvectorator.so`, `vectorator.xml`, bundled Catppuccin Mocha SVG button assets, locales, and `plugin-vectorator.svg` for Wayfire Config Manager (WCM). Restart Wayfire after installation.

## Quick configuration

Disable other decorators and add `vectorator` to `plugins` in `[core]`:

```ini
[core]
plugins = command move resize vectorator

[vectorator]
title_height = 0
button_size = 0
rounded_corner_radius = 5
```

Open Wayfire Config Manager and select **Vectorator** under **Effects** to change sizes, colours, SVG button masks, and shading live without restarting Wayfire.

## Window shadows and removed Pixdecor options

Vectorator does not draw built-in window shadows or titlebar background effects. Add Wayfire's external `winshadows` plugin to `[core]` `plugins` when you want drop shadows.

Remove legacy Pixdecor keys (`overlay_engine`, `effect_type`, `effect_color`, `animate`, `beveled_glass`, `beveled_glass_overlay`, `shadow_radius`, `shadow_color`, `maximized_shadows`, and PNG button paths) from `[vectorator]`.

## Further reading

- [Vectorator website](https://vectorator.wimpys.world)
- [README and full option reference](https://github.com/wimpysworld/vectorator?tab=readme-ov-file)
- [Issue tracker](https://github.com/wimpysworld/vectorator/issues)
