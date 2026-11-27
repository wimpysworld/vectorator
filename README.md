<p align="center">
  <img src="pages/icon.svg" alt="Vectorator icon" width="96" height="96">
</p>

# Vectorator

Vectorator is a configurable vector window decorator for [Wayfire](https://wayfire.org). It draws scale-aware SVG window controls, HiDPI-sharp titlebar text, rounded floating corners, and square maximised frames.

[Website](https://vectorator.wimpys.world) | [Wiki](https://github.com/wimpysworld/vectorator/wiki) | [Issues](https://github.com/wimpysworld/vectorator/issues)

## Wayfire branch compatibility

Use the branch that matches your installed Wayfire release. Do not merge `main` and `wayfire-0.10`, because each branch targets a different Wayfire plugin ABI.

| Branch | Wayfire target | Extra dependency | WCM icon path | Branch-specific options |
| --- | --- | --- | --- | --- |
| `main` | Wayfire 0.11.0 or later | `glm` | `wayfire.pc` `icondir` | `button_layout`, multi-mode `titlebar` (`always`, `windowed`, `maximized`, `never`), default `title_font = sans 12` |
| `wayfire-0.10` | Wayfire 0.10.1 | None | `<datadir>/wcm/icons` | Boolean `titlebar` (`true` or `false`), system font default for `title_font` |

## Highlights

- **Scale-aware SVG window controls:** Ships 16 bundled Catppuccin Mocha control states, supports custom recolourable SVG masks, and falls back to procedural drawing for missing or invalid files.
- **HiDPI-sharp geometry and titlebar text:** Keeps logical pixel sizing constant across output scales, renders through Cairo at the device scale, and centres and ellipsises titles with Pango.
- **Smart tiling and CSD shading:** Draws rounded corners on floating windows and square corners on maximised frames, preserves resize handles on Grid snaps, keeps the top shadow offset when shading CSD windows, and cuts out the content region for translucent windows.
- **Wayfire Config Manager integration:** Installs `vectorator.xml` and `plugin-vectorator.svg` so Vectorator appears under Effects in WCM with live-reloaded options.

## Install

Install the build dependencies: Meson, Ninja, Wayfire development headers, Cairo, `librsvg-2.0`, and `glm` (required on `main`).

Clone the branch for your Wayfire version and set `--prefix` to the prefix of your Wayfire installation.

### Wayfire 0.11 and later (`main`)

```console
git clone https://github.com/wimpysworld/vectorator.git
cd vectorator
meson setup build --prefix=/usr
ninja -C build
sudo ninja -C build install
```

### Wayfire 0.10.1 (`wayfire-0.10`)

```console
git clone -b wayfire-0.10 https://github.com/wimpysworld/vectorator.git
cd vectorator
meson setup build --prefix=/usr
ninja -C build
sudo ninja -C build install
```

The install step installs `libvectorator.so`, `vectorator.xml`, translation catalogues, bundled SVG button assets under `<datadir>/vectorator/buttons`, and `plugin-vectorator.svg` for Wayfire Config Manager. Restart Wayfire after installation.

## Configure

Disable other decorator plugins such as `decoration` or `pixdecor`. Keep your existing `core.plugins` entries and add `vectorator`:

```ini
[core]
plugins = command move resize vectorator
```

Put Vectorator options in the `[vectorator]` section of `wayfire.ini`. All option names use the `vectorator/` prefix in Wayfire's option API.

```ini
[vectorator]
border_size = 5
rounded_corner_radius = 5
title_height = 0
button_size = 0

button_minimize_svg = /path/to/minimize.svg
button_maximize_svg = /path/to/maximize.svg
button_restore_svg = /path/to/restore.svg
button_close_svg = /path/to/close.svg

button_color = 0.803922 0.839216 0.956863 1.0
button_inactive_color = 0.529412 0.533333 0.572549 1.0
button_hover_color = 0.192157 0.196078 0.266667 1.0
button_pressed_color = 0.270588 0.278431 0.352941 1.0
```

### Key options

| Option | Role |
| --- | --- |
| `border_size` | Border width in pixels (default `5`). |
| `titlebar` | Controls titlebar visibility. Boolean (`true` or `false`) on `wayfire-0.10`, or `always`, `windowed`, `maximized`, `never` on `main`. |
| `title_height` | Non-negative titlebar height in logical pixels. `0` uses an automatic height derived from the title font. CSD shade uses this resolved height. |
| `maximized_borders` | Draws side and bottom borders on maximised windows when enabled (default `false`). |
| `ignore_views` / `always_decorate` | Wayfire view criteria strings that disable or force decorations. |
| `title_font` / `title_text_align` | Titlebar font string and alignment (`0` left, `1` centre, `2` right). |
| `fg_color` / `bg_color` | Focused and unfocused border colours. |
| `fg_text_color` / `bg_text_color` | Focused and unfocused titlebar text colours. |
| `rounded_corner_radius` | Corner radius in pixels for floating windows (default `5`). |
| `button_layout` | Left and right button order separated by a colon (`main` only, default `:minimize,maximize,close`). |
| `button_size` | Non-negative square button size in logical pixels. `0` selects `18` or `26`, based on the title font. |
| `button_minimize_svg` | Custom SVG mask for every minimise state. Leave empty to use the bundled controls. |
| `button_maximize_svg` | Custom SVG mask for every maximise state. Leave empty to use the bundled controls. |
| `button_restore_svg` | Custom SVG mask for every restore state. Leave empty to use the bundled controls. |
| `button_close_svg` | Custom SVG mask for every close state. Leave empty to use the bundled controls. |
| `button_color` | Active glyph colour for custom masks and procedural fallbacks. |
| `button_inactive_color` | Inactive glyph colour for custom masks and procedural fallbacks. |
| `button_hover_color` | Hover background colour for custom masks and procedural fallbacks. |
| `button_pressed_color` | Pressed background colour for custom masks and procedural fallbacks. |
| `button_line_thickness` | Stroke thickness for procedural fallback controls (default `0.7`). |
| `enable_shade` / `shade_duration` / `shade_modifier` / `shade_toggle` | Controls window shading into the titlebar by scroll or key binding. |

`title_height` and `button_size` are independent. If either value is positive, Vectorator expands the titlebar when needed to contain the button after applying `button_y_offset`. Changes to either option recreate the decoration frames, so the new size applies without restarting Wayfire.

The logical geometry stays constant across output scales. Vectorator rasterises each button for the output scale and keeps the rendered and pointer bounds equal.

## Bundled controls and custom SVG masks

Empty SVG options use 16 full-colour controls installed with the plugin. Each minimise, maximise, restore, and close control has active, active hover, inactive, and inactive hover assets. Pressed states use the matching hover asset. The bundled colours do not use the palette options.

The bundled controls use the Catppuccin Mocha palette:

- Active minimise circle: `#f9e2af`
- Active maximise and restore circles: `#a6e3a1`
- Active close circle: `#f38ba8`
- Inactive circles: `#45475a`
- Active glyphs: `#cdd6f4`
- Inactive glyphs: `#878892`
- Hover backgrounds: `#313244`

A configured SVG path overrides all four states of its control. Vectorator treats the custom SVG as an alpha mask and recolours it with the palette options. If one source is missing, blank, or invalid, Vectorator uses the procedural fallback for that exact state. Changes to an SVG option path or a colour option apply without restarting Wayfire.

> [!WARNING]
> Vectorator removes the `overlay_engine`, `effect_type`, `effect_color`, `animate`, `beveled_glass`, and `beveled_glass_overlay` options. It also removes `shadow_radius`, `shadow_color`, and `maximized_shadows`. Remove these keys from `[vectorator]`. Enable Wayfire's external `winshadows` plugin if you need window shadows.
>
> Vectorator also removes Pixdecor's PNG button options. It has no compatibility reader, so existing PNG options do not migrate automatically.

## Licence and credit

Vectorator is a fork of [Pixdecor](https://github.com/soreau/pixdecor) by Scott Moreau. Pixdecor also credits Ilia Bozhinov and Andrew Pliatsikas. Vectorator keeps Pixdecor's [MIT licence](LICENSE).
