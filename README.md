# PB Kit

Shared plugin framework of the PB plugins: parameters, presets, translations, test helpers and the plugin template.

Part of [Faderhaus](https://github.com/Faderhaus-vst), the free open-source plugin suite for Windows.

## Build

PB Kit is not built on its own. Every PB plugin carries a copy of `kit/` and builds by itself.

- `kit/` – shared plugin code (`PbKit.cmake`, parameters, presets, translations, test helpers)
- `template/` – starting point for a new plugin (`new-plugin.ps1` creates one)
- `sync.ps1` – copies `kit/` into the plugin folders next to this one

To try the template, copy it to a new folder, add JUCE as `libs/JUCE` and a copy of the Design System's `design/` folder, then build it like any PB plugin (see a plugin repo's README).

## License

PB Kit is licensed under the [GNU Affero General Public License v3.0](LICENSE).

Third-party code:

- `kit/` is a copy of [PB Kit](https://github.com/Faderhaus-vst/pb-kit) and `design/` a copy of the [Design System](https://github.com/Faderhaus-vst/design-system); both are AGPLv3 and are changed there, not here.

## Contributing

Issues welcome; this repo is maintained by the owner, pull requests may not be merged.
