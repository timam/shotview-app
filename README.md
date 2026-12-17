# VShot

VShot opens local photos over a dimmed desktop on macOS and Windows. Browse the current folder, zoom toward the pointer, or start a slideshow. The viewer works offline.

## Build the desktop viewer

Use a C++20 compiler, CMake 3.25+, Ninja and Qt 6.9+ with Qt Quick, Quick Controls, SVG, image formats, Qt Test and the SQLite driver. The tested development toolchain is Apple Clang 21, Qt 6.12.1, CMake 4.5.1, LibRaw 0.22.3, Exiv2 0.28.9 and libheif 1.23.7 on an Apple silicon Mac.

### macOS

Install Xcode and select its developer tools. With Homebrew, run the following from the repository root.

```sh
brew install cmake ninja qtbase qtdeclarative qtimageformats qtsvg libraw exiv2 libheif
cmake --preset release
cmake --build --preset release
ctest --preset release
open build/release/VShot.app --args "$PWD/prototype/photos/IMG_2845.jpg"
```

VShot always opens as a borderless overlay. Press **F** to switch between fitting the photo between the controls and fitting it to the whole screen. Open the app without a filename for the photo picker button.

Move the pointer to the top edge to reveal VShot’s native menus. The Dock stays hidden while VShot is active. The filename and position flank the bottom buttons. On narrow screens they sit above the filmstrip. **File → Recent Folders** keeps the last eight local folders in VShot’s settings. Choose **Clear Menu** there to erase the list.

The deployment target is macOS 14.4 on Apple silicon and Intel. Homebrew bottles on the development machine require macOS 27. To test the minimum OS, build with a Qt SDK and codec libraries targeting 14.4 for the intended architecture.

### Windows 11 x64

Use a Visual Studio 2022 x64 developer PowerShell with Ninja, CMake, Qt 6.12.1 for MSVC and vcpkg installed. Set `CMAKE_PREFIX_PATH` to the Qt kit directory, add its bin directory to PATH and set `VCPKG_ROOT` to your vcpkg installation. Enable the HEVC and AV1 decoders in [libheif](https://github.com/microsoft/vcpkg/blob/master/ports/libheif/vcpkg.json).

```powershell
vcpkg install libraw:x64-windows exiv2:x64-windows 'libheif[core,libde265,dav1d]:x64-windows'
cmake --preset release "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build --preset release
ctest --preset release
.\build\release\VShot.exe .\prototype\photos\IMG_2845.jpg
```

To add a development build to the current user's Open With menu, run `.\src\platform\windows\OpenWith.ps1 -Executable .\build\release\VShot.exe`. Repeat with `-Unregister` to remove that entry. The script leaves default associations unchanged.

## Controls

| Action | Input |
| --- | --- |
| Open a photo or folder | O, File menu on Mac, Windows header or drop |
| Browse | Previous and Next beside Play, arrow keys, swipe, or click or scroll over the filmstrip |
| Zoom and pan | Wheel or pinch over the image, then drag |
| Fit or actual size | Double-click, 0 or 1 |
| Grid, filmstrip, fit to screen | G, T, F |
| Slideshow | Space |
| Favorite, information | H, I |
| Rotate right or left | R or Shift+R |
| Save rotation | Cmd+S or Ctrl+S |
| Request Trash or Recycle Bin | Delete or Backspace, then confirm |
| Shortcuts | ? |
| Close | Esc or click the exposed backdrop |

Move over the filmstrip to enlarge the thumbnails. The current photo stays centered above the play button, with smaller previews on either side. Click any thumbnail to open it.

At fit, controls fade after two idle seconds, even with the pointer resting on a thumbnail. Move the pointer to bring them back. Zooming past fit hides them immediately. Move to the top edge for menus or the header, or to the bottom for photo controls. The sides stay clear. Preferences control sorting, RAW/JPEG grouping and slideshow behavior.

Viewing leaves files unchanged. Rotation stays in memory until you explicitly save. VShot updates JPEG orientation without recompressing the photo. It declines unsupported metadata layouts, symlinks, files over 256 MiB and non-JPEG saves. Check the exact target before confirming deletion, especially for grouped photos. Favorites are stored by absolute path in a local SQLite database. Thumbnails persist separately in the application cache.

## Development and verification

Replace `release` with `debug` for a debug build. Run `cmake --build --preset release --target VShot_qmllint` for QML linting. The test suite uses temporary files, Qt test storage and a local socket. Offscreen tests cover navigation, zoom, file handling and image formats, including a synthetic DNG. Set `VSHOT_CAPTURE=1` for fit and zoom captures or `VSHOT_BENCHMARK=1` for 30 warm opens and 100 cached transitions when running `ctest --preset release -V -R viewer`. The offscreen benchmark includes rendering and excludes monitor scanout.

Stage local dependencies with `cmake --install build/release --prefix build/stage`. Verify the resulting build on a clean target machine before sharing. Distribution, signing, licensing and update delivery are deferred.

## Project references

- [Desktop requirements](docs/REQUIREMENTS.md)
- [Development guidelines](AGENTS.md)
- [Implementation plan and validation status](IMPLEMENTATION_PLAN.md)
- [Offline browser prototype](prototype/index.html) and [prototype guide](prototype/README.md)
