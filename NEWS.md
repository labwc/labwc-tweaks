# Changelog

This file contains significant user-visible changes for each version.

The format is based on [Keep a Changelog]

## [Unreleased]

## [0.3.0] - 2026-12-20

### Added

- Expand coverage to include most configuration options in labwc 0.9.3,
  specifically including the items listed below. [#291] @wesferr
  - Appearance:
    - titlebar layout, showTitle, keepBorder, fallbackAppIcon, and per-
      place `<theme><font place="...">` configuration with normal, italic,
      and oblique slant support.
    - Behaviour & Keyboard:
      - `<core>`: adaptiveSync, allowTearing, primarySelection,
        xwaylandPersistence, autoEnableOutputs, reuseOutputMode,
        promptCommand)
      - `<snapping>`: range and overlay/delay inner/outer
      - `<menu>` showIcons, ignoreButtonReleasePeriod
      - `<keyboard><layoutScope>`
    - Workspaces:
      - `<desktops>`: popupTime, workspace count + prefix, or custom
        `<names>` list
    - Window Switcher:
      - `<windowSwitcher>`: style, OSD, preview, outlines, allWorkspaces,
        show, and `<fields>` columns/widths
    - Regions & Margins:
      - `<regions><region>`: with default presets and global/per-output
        `<margin>`.
    - Window Rules:
      - `<windowRules><windowRule>` with identifier/title/type matching,
        properties (serverDecoration, skipTaskbar, skipWindowSwitcher,
        ignoreFocusRequest, ignoreConfigureRequest, fixedPosition), and
        actions.
    - Mouse Bindings:
      - `<mouse>`: doubleClickTime, `<default/>`, `<context>`, and
        `<mousebind>` for buttons/scroll directions, automatically pruning
        empty `<context>` nodes.
    - Touchscreen & Drawing Tablet:
      - Full configuration for `<touch>`
      - `<tablet>`: rotation, mouseEmulation, mapToOutput, button `<map>`
        entries) and `<tabletTool>`.
    - Mouse:
      - Per-category and per-device libinput profiles
      - Support for multiple `<libinput><device category="...">` entries
        without clobbering the default profile or custom acceleration
        curves (motionCurve, scrollCurve, fallbackCurve) on other devices.
      - Proper isolation between the default `<device>` and extra device
        profiles across Mouse, Touchscreen, and AccelCurveEditor.

### Fixed

- On the about tab, show the labwc-tweaks version correctly @johanmalm

## [0.2.0] - 2026-10-30

### Added

- mouse: add custom pointer acceleration profiles (requires labwc >= 0.20.3)
  @kgagne [#274]
- behaviour: add `raiseOnFocusDelay` and `onbutton` scroll method @stefonarch
  [#248]
- about: add wlroots version @stefonarch [#247]
- Add `format-xml` helper @johanmalm [#238]

[Keep a Changelog]: https://keepachangelog.com/en/1.1.0/

[Unreleased]: https://github.com/labwc/labwc-tweaks/compare/0.2.0...HEAD
[0.3.0]: https://github.com/labwc/labwc-tweaks/compare/0.2.0...0.3.0
[0.2.0]: https://github.com/labwc/labwc-tweaks/compare/0.1.0...0.2.0

[#238]: https://github.com/labwc/labwc-tweaks/pull/238
[#247]: https://github.com/labwc/labwc-tweaks/pull/247
[#248]: https://github.com/labwc/labwc-tweaks/pull/248
[#274]: https://github.com/labwc/labwc-tweaks/pull/274
