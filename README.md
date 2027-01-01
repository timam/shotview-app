# ShotView

ShotView opens local photos over a dimmed desktop on macOS and Windows. Browse the current folder, zoom toward the pointer, or start a slideshow. The viewer works offline; only the map in the photo information comes from the internet.

## Build the desktop viewer

Use C11 and C++20 compilers, CMake 3.25+, Ninja and Qt 6.10+ with Qt Quick, Quick Controls, SVG, image formats, Qt Test and the SQLite driver. The tested development toolchain is Apple Clang 21, Qt 6.12.1, CMake 4.5.1 and LibRaw 0.22.3 on an Apple silicon Mac. Windows also needs Exiv2 and libheif. On macOS, Image I/O reads HEIC, AVIF and photo details.

On first configuration, CMake downloads the pinned [GoPro GPR SDK](https://github.com/gopro/gpr/tree/446c736a38fb14f51343605c0780d347dc602f89) and verifies its SHA-256 hash. For an offline build, use `cmake --preset release -DFETCHCONTENT_SOURCE_DIR_GOPRO=/absolute/path/to/extracted/gpr` with the complete source tree, including test samples. The install step packages the VC-5 decoder helper beside the ShotView executable and includes the SDK’s MIT license.

### macOS

Install Xcode and select its developer tools. With Homebrew, run the following from the repository root.

```sh
brew install cmake ninja qtbase qtdeclarative qtimageformats qtsvg libraw
make run
```

The Makefile configures the existing CMake presets automatically. Run these commands from the repository root.

| Command | Action |
| --- | --- |
| `make run` | Build and launch the release viewer with the sample lake photo |
| `make dev` | Build and launch the debug viewer with the same photo |
| `make install` | Install the local Mac build in `/Applications` and start it fresh, as for a first-time user |
| `make appstore` | Build a sandboxed copy for the Mac App Store |
| `make build` | Build the release viewer and tests |
| `make test` | Build and run the release test suites |
| `make qa` | Run the release suites and QML lint, then exercise the native viewer on connected displays |
| `make clean` | Clean compiled outputs from both presets, keeping CMake configuration and design previews |

To choose another image, use `make run PHOTO="path/to/my photo.jpg"` or `make dev PHOTO="path/to/my photo.jpg"`. Quit ShotView before switching builds. If it’s already running, it opens the photo in the existing instance.

#### Sigma X3F

Sigma decoding requires a LibRaw build with `USE_X3FTOOLS`. To use a local build, point the release preset at its headers and thread-safe library before running `make install`. The CMake cache retains this choice until the build directory is removed.

```sh
cmake --preset release \
  -DLIBRAW_INCLUDE_DIR="$PWD/build/libraw-x3f/include" \
  -DLIBRAW_LIBRARY="$PWD/build/libraw-x3f/lib/libraw_r.dylib"
```

#### Install and choose a default viewer

Run `make install`. It closes ShotView if it is open, and checks the new bundle before replacing an existing copy. It then moves ShotView’s settings, favorites, recent folders and thumbnails to the Trash, where you can recover them, and clears the folder access you gave ShotView, so macOS asks again. Formats you made ShotView the default for go back to Preview; macOS may ask you to confirm each one. Your photos stay as they are. Finder lists ShotView under **Open With**.

Once a photo has been open for two seconds, the filmstrip parts around the question **ALWAYS OPEN JPEG IN SHOTVIEW?**, with that photo’s format. It asks once per visit. If you click **YES**, macOS 26.4 and newer ask you to confirm. After × (**Not Now**), or 12 seconds without an answer, the filmstrip closes. ShotView may ask about that format once more, on another day.

To change a default later, open **ShotView → Preferences…** (⌘,). Point at **DEFAULT FOR** and click a format. Filled formats already open in ShotView, and clicking one gives it back to Preview. macOS may ask you to confirm. macOS often picks ShotView for RAW by itself, because ShotView names each camera’s format. ShotView only requests the selected format, and skips formats it already opens by default. For a one-off open, use **Open With → ShotView** in Finder.

Open one photo and the filmstrip shows its whole folder. macOS may ask once about Desktop, Documents, Downloads, a removable drive or a network drive. Until you answer, the photo shows without a filmstrip. After **Don’t Allow**, the filmstrip shows that photo alone. You can change your answer in **System Settings → Privacy & Security → Files and Folders**.

The installer signs the app locally, so macOS may ask again after a rebuild.

#### macOS disk image

Run `make dmg` to create a local test disk image at `build/ShotView.dmg`. Double-click it, then drag ShotView onto Applications. Quit ShotView before replacing an existing copy. The first run downloads [dmgbuild](https://github.com/dmgbuild/dmgbuild) into `build/dmg-tools`, which lays out the window without controlling Finder. After editing `scripts/macos/installer/dmg-background.svg`, export it again as `dmg-background.png` (720 × 310) and `dmg-background@2x.png` (1440 × 620). For public distribution, sign the app with Developer ID Application, then notarize and staple the disk image.

#### Native macOS Installer package

Run `make pkg` to create an unsigned local test package at `build/ShotView.pkg`. Double-click the package to open Apple’s Installer. It installs to `/Applications/ShotView.app` and may request administrator authorization. Quit ShotView before installing over an existing copy. For public distribution, sign the app with Developer ID Application and the package with Developer ID Installer, then notarize and staple the package.

#### Mac App Store build

Run `make appstore` to create a sandboxed test copy at `build/appstore/ShotView.app`. It uses its own app ID, so it keeps separate settings from an installed ShotView.

The sandboxed build no longer matches the app and will be replaced.

For a build to upload, set the variables below. The command then creates `build/ShotView-AppStore.pkg`.

The first run downloads about 380 MB into `build/appstore-sdk`: the official Qt 6.12.1, and the sources of LibRaw, libjpeg-turbo and LLVM’s OpenMP, which it builds for macOS 14.4. Homebrew’s libraries only run on the macOS version they were installed for. Packaging stops if a bundled library needs a newer macOS than ShotView supports.

| Variable | Value |
| --- | --- |
| `SIGN_IDENTITY` | Apple Distribution certificate name |
| `INSTALLER_IDENTITY` | Mac Installer Distribution certificate name |
| `TEAM_ID` | Apple Developer team ID |
| `PROVISIONING_PROFILE` | Path to the Mac App Store provisioning profile |

ShotView always opens as a borderless overlay on the display under the pointer. Opening another photo from outside the app moves it there; browsing inside it never does. Press **F** to switch between fitting the photo between the controls and fitting it to the whole screen. Open the app without a photo and a landscape says **OPEN A PHOTO**. Click it, or drop a photo. On macOS, **SEE HOW** starts six short lessons until you have opened a first photo. **Help → See How** always lists them. On macOS, open Finder and the landscape fills the screen and shows where to drag your photo, beside Finder’s windows. You can also right-click a photo in Finder and choose **Open With → ShotView**.

Move the pointer to the top edge to reveal ShotView’s native menus. Move it to the Dock’s edge to reveal the Dock. The Dock and menu bar hide while a photo is open or the tour runs, and come back when neither is. They hide only while ShotView is active. **File → Recent Folders** keeps the last eight local folders in ShotView’s settings. Choose **Clear Menu** there to erase the list.

ShotView supports macOS 14.4 and later on Apple silicon. Local builds use Homebrew’s libraries, which only run on the macOS version they were installed for. `make appstore` uses libraries that run on macOS 14.4.

### Windows 11 x64

Use a Visual Studio 2022 x64 developer PowerShell with Ninja, CMake, Qt 6.12.1 for MSVC and vcpkg installed. Set `CMAKE_PREFIX_PATH` to the Qt kit directory, add its bin directory to PATH and set `VCPKG_ROOT` to your vcpkg installation. Enable the HEVC and AV1 decoders in [libheif](https://github.com/microsoft/vcpkg/blob/master/ports/libheif/vcpkg.json).

```powershell
vcpkg install libraw:x64-windows exiv2:x64-windows 'libheif[core,libde265,dav1d]:x64-windows'
cmake --preset release "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build --preset release
ctest --preset release
.\build\release\ShotView.exe .\prototype\photos\IMG_2845.jpg
```

To add a development build to the current user's Open With menu, run `.\src\platform\windows\OpenWith.ps1 -Executable .\build\release\ShotView.exe`. Repeat with `-Unregister` to remove that entry. The script leaves default associations unchanged.

## Controls

| Action | Input |
| --- | --- |
| Open a photo or folder | O, File menu on Mac, Windows header or drop |
| Browse | Previous and Next beside Play, arrow keys, touchscreen swipe, or click or scroll over the filmstrip |
| Move the photo | Click and drag at any zoom level, or use the arrow keys when zoomed in. Press 0 to recenter and fit |
| Zoom | Wheel or pinch over the photo |
| Fit or actual size | Double-click the photo, or press 0 or 1 |
| Grid, filmstrip, fit to screen | G, T, F |
| Slideshow | Space |
| Favorite, information | H, I |
| Rotate right or left | R or Shift+R |
| Save rotation | Cmd+S or Ctrl+S |
| First or last photo | Home or End (Mac) |
| Open in your usual app, or in another one | E, ⇧E (Mac) |
| Show in Finder | ⇧⌘R |
| Copy photo or file path | ⌘C or ⌥⌘C (Mac) |
| Move to Trash or Recycle Bin | Delete, Backspace, or ⌘⌫ (Mac). The filmstrip asks first: Return or **YES** moves the photo, Esc keeps it |
| Take a photo back from the Trash | **UNDO** in the filmstrip, or ⌘Z (Mac), until ShotView closes |
| Minimize | ⌘M (Mac) |
| Shortcuts | ?, or **SHORTCUTS** in Preferences |
| Close | Esc or × in the top-right corner. On Mac, also **Quit** in the ShotView menu or the Dock |

The bottom row shows the thumbnails in the center, with previous and next at their ends. The slideshow, share and Open in buttons sit in the top-left corner, and the favorite star and × in the top-right. Share opens the macOS share menu; nothing is sent until you pick a destination. All of them fade with the controls. The selected photo has a thin outline in one of its own colors, chosen to stand out from it. Hover over a thumbnail to enlarge it or click to open it. On narrow screens the thumbnails move above the row.

On Mac, the dashed place beside Share opens the photo in another app. The first app you pick opens it and becomes your usual app; its own icon, in white, takes that place, and a click or **E** opens the next photo there. For another app, point at the icon and click the arrow, or press **⇧E**, then type or pick a name. That is for this time only; click the dot beside a name to make it the usual app. **OTHER APP** finds one that isn’t listed. RAW photos get their own usual app if yours can’t open them. The other app works on your original file, so ShotView first asks about a rotation you haven’t saved. When you come back, the photo shows your edits.

Press **+** or **−** to zoom in steps. Press **I** for photo information. The photo makes room for its name, a drawing of its camera, the lens and settings, its date and size, and where it was taken on a map, which follow it as you browse; a small window shows them below it. Its values can be selected and copied. The filmstrip moves with the photo and stays centered under it. Press **I** or Esc to close them.

The map loads by itself, and only while the photo information is open on a photo with a place. ShotView then asks tiles.openfreemap.org and tiles.mapterhorn.com for the map squares around that place. They learn your internet address and which squares you ask for, and so roughly where the photo was taken, but never its exact coordinates, its name or the photo itself. Squares stay on your computer for the next look. If a map doesn’t load, click **SHOW THE MAP** to try again. To ask for none at all, set **MAPS** to **HIDE** under **VIEWING** in Preferences; the region and coordinates, which ShotView knows by itself, stay. The maps come from [OpenFreeMap](https://openfreemap.org/), [© OpenMapTiles](https://openmaptiles.org/) and [© OpenStreetMap](https://www.openstreetmap.org/copyright). The land’s heights come from [Mapterhorn](https://mapterhorn.com/attribution), and the regions from [Natural Earth](https://www.naturalearthdata.com/about/terms-of-use/).

Find rotation and photo information in the **Photo** menu on macOS or **More options** on Windows.

At fit, controls fade after two idle seconds, even with the pointer resting on a thumbnail. Move the pointer to bring them back. Zooming past fit hides them immediately. Move to the top edge for menus or the header, or to the bottom for photo controls. The sides stay clear.

When you open a photo, ShotView prepares up to two photos on either side. As you browse, it looks up to five photos ahead in your current direction and two behind. It prepares fewer photos when memory is limited.

ShotView shows the JPEG inside a RAW file, such as a Canon CR3, if it covers the screen: same shape, long side at least 90% of what’s needed. Otherwise it develops the RAW, as it always does in a stack, to zoom past fit or copy. A held arrow key still shows previews until you pause. Colors and framing may shift slightly after developing.

On macOS, Core Image develops on the graphics chip. LibRaw, on the processor, takes unsupported cameras, GoPro GPR, files that look incomplete or have a data length it doesn’t know, and Macs without a working graphics chip. Windows uses LibRaw. Both use the camera’s white balance, else daylight.

LibRaw can develop large Bayer RAW photos at half size if that covers the fit view. Zooming loads full resolution while the current image stays.

For GoPro GPR stills, ShotView generates a preview at one quarter of the sensor width and height, then develops the full image in memory with the camera’s white balance. This works with single-tile VC-5 files up to 64 MiB and 64 megapixels. Samples from HERO5 through HERO11 Black and Fusion have been tested on macOS.

Camera support depends on LibRaw, on Core Image on macOS, and on the camera's compression mode. The viewer recognizes 3FR, ARW, CR2, CR3, CRW, DCR, DNG, ERF, FFF, GPR, IIQ, KDC, MDC, MOS, MRW, NEF, NRW, ORF, ORI, PEF, RAF, RAW, RW2, RWL, SR2, SRF, SRW, STI and X3F. ARRI ARI is unsupported.

The viewer also accepts HIF alongside HEIC and HEIF. On macOS, Image I/O adds JPEG 2000 (JP2), JPEG XL, OpenEXR and Radiance HDR. These are single-image previews rendered for SDR displays. ShotView does not expose individual layers or HDR display controls.

On macOS 15 or later, JPEG and HEIC photos with extra HDR brightness, such as those from recent phones, show it when the display supports HDR. Text, the filmstrip and other photos keep their normal colors. On other displays, and on Windows, these photos show their normal version.

Viewing leaves files unchanged. Rotation stays in memory until you explicitly save. ShotView updates JPEG orientation without recompressing the photo. It declines unsupported metadata layouts, symlinks, files over 256 MiB and non-JPEG saves. Check the exact target before confirming deletion, especially for grouped photos. Favorites are stored by absolute path in a local SQLite database. Thumbnails persist separately in the application cache.

After a display move or resize, the overlay fills the destination screen. Photo scaling still follows the current fit or zoom setting. If a photo’s contents change on disk, ShotView shows the new version when you zoom in. It won’t save or delete a version you haven’t seen: choose **Reload** first. Tags and other details don’t count as changes. A replacement starts with its own orientation.

Messages appear as one line over the photo. They close after 4 seconds, or 8 if there is something to choose, and stay while the pointer is on them. Press Esc or click × to close one sooner.

## Preferences

Open **ShotView → Preferences…** on Mac or choose **Preferences…** from the viewer’s **More options** menu on Windows. Changes apply immediately. The photo dims and becomes the page, and a row of frames takes the filmstrip’s place. Point at a frame or click it to open its settings. A filled word is on and a hollow one is off, so click a hollow word to choose it. Press Esc, or click × or outside the photo to close Preferences.

- **DEFAULT FOR**, on Mac, shows every supported format in a pane over the photo. Click a format to open its photos in ShotView by default, and confirm in the window macOS shows. Its pane then lifts, and the photo shines through. Click it again to give the format back to Preview. Type a format or a camera maker, such as CR3 or Nikon, to find it.
- **BROWSING** controls what ShotView starts with, sort order, stacks, what happens at the last photo, scrolling and Trash. **STACK** shows a RAW and the JPEG or HEIC the camera saved with it as one photo. Press **↑** for the RAW and **↓** for the JPEG or HEIC, or click the open thumbnail; your choice stays for the next stacks. **AT THE END** applies to browsing and slideshows. **RIGHT AWAY** moves photos to Trash without a question.
- **VIEWING** controls how dark the desktop is, how long controls stay visible, the filmstrip and the maps in the photo information. Drag through **DARK**.
- **SLIDESHOW** controls the time each photo is shown, from a second to an hour, and the order. Click a number, scroll or type one.
- **SHORTCUTS** shows the keys ShotView uses where they are on a US keyboard. Press **?** to open it from a photo. Hold ⌘ (Ctrl on Windows), or click it, to see what the keys do with it. On Mac, ⇧ and ⌥ add more. Keys only light up here, except those that move around Preferences or close it.
- **ABOUT** shows ShotView’s version and links to OpenFreeMap, OpenMapTiles and OpenStreetMap, where the maps come from. On Mac, **About ShotView** in the menu opens it.

On the keyboard, ← and → move between settings, ↑ and ↓ between choices, and Return chooses. Under **DEFAULT FOR**, ↓ enters the formats and the arrow keys move between them.

## Development and verification

Run `make qa` from an interactive Mac desktop. It opens test windows, moves the overlay between displays, and sends one generated JPEG to the system Trash. It never empties Trash. Leave the windows focused until the tests finish. For a headless run use `make test`. To run just the end-to-end suite after building, use `ctest --preset release -R '^e2e$'`.

The end-to-end suite loads the viewer QML and exercises controls against temporary files and a separate test database. It covers browsing, grid navigation, playback, favorites across viewer restarts, JPEG rotation, Trash confirmation, file replacement, damaged images and empty folders. Its 10,000 small JPEGs have distinct numbered comments and identical pixels. This checks large folder navigation. Use a real photo library to assess full-resolution decoding performance.

Replace `release` with `debug` for a debug build. Run `cmake --build --preset release --target ShotView_qmllint` for QML linting. The test suite uses temporary files, Qt test storage and a local socket. Offscreen tests cover navigation, zoom, file handling and image formats, including a synthetic DNG, and the region names. `scripts/regions.py` writes their table, `assets/map/regions.bin`, from Natural Earth’s public domain data; its first lines say how. Set `SHOTVIEW_CAPTURE=1` for fit and zoom captures or `SHOTVIEW_BENCHMARK=1` for 30 warm opens and 100 cached transitions when running `ctest --preset release -V -R viewer`. The offscreen benchmark includes rendering and excludes monitor scanout.

Stage local dependencies with `cmake --install build/release --prefix build/stage`. Verify the resulting build on a clean target machine before sharing. Distribution, signing, licensing and update delivery are deferred.

## Project references

- [Desktop requirements](docs/REQUIREMENTS.md)
- [Development guidelines](AGENTS.md)
- [Implementation plan and validation status](IMPLEMENTATION_PLAN.md)
- [Offline browser prototype](prototype/index.html) and [prototype guide](prototype/README.md)
