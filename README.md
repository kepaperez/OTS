# OTS Audio Plugins

OTS is a collection of audio plugins built with [JUCE](https://juce.com/) and modern web UI technologies.

The name **OTS** means "noise" or "sound" in a dialectal or older form of Euskera. In standard Euskera, it is written with an initial *h* as **hots**. The *h* is silent in many dialects, especially in Hegoalde, so *ots* and *hots* sound the same; *ots* can therefore also appear in dialectal or historical writing.

Visit the [OTS website](https://kepaperez.github.io/OTS/) for plugin downloads and project information.

## Plugins

| Plugin | Description | Status |
| --- | --- | --- |
| [OTS-Saturation](OTS-Saturation) | A one-knob saturation plugin with clean, crunchy, and distorted modes | Active |

Additional plugins will be added to this repository as separate folders.

## Repository layout

- `OTS-Saturation/` - Saturation plugin source, build configuration, and web UI.
- `OTS/` - Project notes and reference material.
- `web/` - The Astro source for the public website.

## Requirements

- CMake 3.22 or newer
- Git
- Visual Studio 2022 with the C++ desktop workload on Windows, or Xcode on macOS

The OTS-Saturation UI requires Node.js 18 or newer. The Astro website requires Node.js 22.23.4 or newer.

## Website development

```powershell
cd web
npm install
npm run dev
```

Create a production build with `npm run build`; Astro writes the static website to `web/dist/`.

## Build a plugin

Each plugin is self-contained in its own folder. For example, build OTS-Saturation:

```powershell
cd OTS-Saturation

# Build the UI after cloning and whenever the UI changes
cd ui
npm install
npm run build
cd ..

# Configure and build
cmake -B build
cmake --build build --config Release
```

Plugin-specific build and installation details are documented in the [OTS-Saturation README](OTS-Saturation/README.md).

## Website deployment

The Astro website in `web/` is built and deployed automatically by [GitHub Actions](.github/workflows/pages.yml) whenever changes are pushed to `main`.

In the repository settings, open **Pages** and set **Build and deployment** to **GitHub Actions**. The site will then be available at `https://kepaperez.github.io/OTS/`.

## License

License terms have not yet been added to this repository.
