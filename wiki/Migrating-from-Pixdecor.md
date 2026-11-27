# Migrating from Pixdecor

Vectorator is a fork of Pixdecor that replaces legacy titlebar effects, built-in shadows, and PNG button paths with vector SVG controls and cleaner Wayfire plugin boundaries.

## Switch `[core]` and rename `[pixdecor]`

1. Install Vectorator from the branch matching your Wayfire version (see [Installation and branches](Installation-and-Branches)).
2. Open `~/.config/wayfire.ini`.
3. Replace `pixdecor` with `vectorator` in `[core]` `plugins`.
4. Rename the `[pixdecor]` section header to `[vectorator]`.
5. Update any external scripts or IPC calls from `pixdecor/<option>` to `vectorator/<option>`.

## Remove legacy effect and shadow keys

Vectorator removes Pixdecor's titlebar overlay effects and built-in window shadows. Delete these keys from `[vectorator]`:

| Removed key | Category | Replacement |
| --- | --- | --- |
| `overlay_engine` | Titlebar effect | Removed. Delete from `[vectorator]`. |
| `effect_type` | Titlebar effect | Removed. Delete from `[vectorator]`. |
| `effect_color` | Titlebar effect | Removed. Delete from `[vectorator]`. |
| `animate` | Titlebar effect | Removed. Delete from `[vectorator]`. |
| `beveled_glass` | Titlebar effect | Removed. Delete from `[vectorator]`. |
| `beveled_glass_overlay` | Titlebar effect | Removed. Delete from `[vectorator]`. |
| `shadow_radius` | Built-in shadow | Enable Wayfire's external `winshadows` plugin. |
| `shadow_color` | Built-in shadow | Configure shadows in `[winshadows]`. |
| `maximized_shadows` | Built-in shadow | Configure shadows in `[winshadows]`. |

## Pair Vectorator with `winshadows`

When you want drop shadows around decorated windows, enable Wayfire's external `winshadows` plugin alongside `vectorator`:

```ini
[core]
plugins = command move resize vectorator winshadows
```

Configure shadow radius, offsets, and colours in `[winshadows]` rather than `[vectorator]`.

## Replace removed PNG button options

Vectorator removes all of Pixdecor's PNG button image options. It includes no compatibility reader, so existing PNG paths do not migrate automatically.

Choose one of two replacements:

- **Use bundled Catppuccin Mocha SVG controls:** Delete the old PNG options and leave `button_minimize_svg`, `button_maximize_svg`, `button_restore_svg`, and `button_close_svg` empty.
- **Use custom SVG masks:** Convert your icons to monochrome SVGs and point `button_minimize_svg`, `button_maximize_svg`, `button_restore_svg`, and `button_close_svg` at those files. See [Button themes and SVG masks](Button-Themes-and-SVG-Masks) for alpha-mask recolouring and palette options.

## Before and after example

### Previous Pixdecor configuration

```ini
[core]
plugins = command move resize pixdecor

[pixdecor]
border_size = 5
rounded_corner_radius = 6
effect_type = none
overlay_engine = rounded_corners
shadow_radius = 60
shadow_color = 0.0 0.0 0.0 0.5
maximized_shadows = false
```

### Updated Vectorator configuration

```ini
[core]
plugins = command move resize vectorator winshadows

[vectorator]
border_size = 5
rounded_corner_radius = 6
title_height = 0
button_size = 0
```

Restart Wayfire after saving `wayfire.ini` to switch from `pixdecor` to `vectorator`.
