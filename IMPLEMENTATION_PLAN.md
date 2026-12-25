# ShotView desktop implementation plan

**Target** — C++20, Qt 6, Qt Quick/QML and CMake on macOS and Windows.

Open a local photo from Finder or File Explorer over a dimmed desktop. Browse nearby images, zoom into details and return to the desktop with Esc. The first milestone spans phases 1–3. Prove single-photo opening, desktop restoration and edge-to-edge zoom on both platforms before building the folder browser.

[Prototype v8](prototype/index.html) · [Fit view](prototype/previews/preview.png) · [Zoomed photo](prototype/previews/zoom-hidden.png) · [Filmstrip overlay](prototype/previews/zoom-preview.png)

Follow the [desktop requirements](docs/REQUIREMENTS.md) for product decisions and the prototype for visual behavior. Keep the prototype runnable offline. The desktop app works offline, with optional update checks. Product licensing, distribution and update delivery remain deferred.

## Progress and remaining checks

The native viewer is implemented. Keep this tracker until desktop validation is complete. Use the [build guide](README.md) for reproducible commands.

| Area | Verified locally | Remaining validation |
| --- | --- | --- |
| Build | Apple silicon, macOS 27.2.1, Qt 6.12.1, Apple Clang 21, Ninja, debug and release | Hosted CI, Windows 11 x64 and macOS 14.4 with compatible libraries |
| Viewer | Native Qt window navigation and offscreen Qt Quick tests, fit, actual size, zoom, edge reveal, grid and filmstrip | Multiple monitors, Dock and taskbar restoration, physical trackpad, VoiceOver and Narrator |
| Imaging | 13 sample JPEGs, synthetic Bayer DNG, bitmap, TIFF, HEIC, AVIF, GIF, animated WebP, APNG, EXIF, JPEG rotation and ICC conversion | Real camera models and calibrated wide-gamut displays, Windows codecs |
| Storage | Favorites across sessions, grouping, sorting, replaced-file protection, rejected Trash operations and single-instance forwarding | Live system Trash and Recycle Bin on disposable files, unavailable volumes and permissions |
| Performance | 1,000-file navigation and 48 MP preview to full-resolution upgrade | Cold launch measurements, sustained memory and GPU measurements on target hardware |
| Deployment | Local development builds and a Mac staging check with image and SQLite plugins | Clean-machine tests on each platform and Windows Open With registration |

Release measurements on this Apple silicon development Mac used a 1,727 × 997 offscreen software window. With a cached 2,000-pixel JPEG, p95 was 3 ms for 30 repeated opens and 4 ms for 100 transitions between two cached images. These timings include window capture and exclude physical presentation and initial process launch. The separate large-folder and 48 MP session tests peaked at 253 MiB resident memory, including test fixture generation.

## 1. Establish a reproducible build

**Targets** — macOS 14.4+ on Apple silicon, and Windows 11 x64. Use Qt 6.12.1 as the tested development baseline, using Apple Clang and MSVC 2022. Verify the oldest supported OS versions. See [Qt for macOS](https://doc.qt.io/qt-6/macos.html) and [Qt for Windows](https://doc.qt.io/qt-6/windows.html).

- Record the tested Qt patch, compiler, image plugins and SQLite driver in the build instructions.
- Create a root `CMakeLists.txt` and shared `CMakePresets.json` for configure, build and test. Keep machine-specific SDK paths in ignored user presets. Create an application target, a testable C++ core and a QML module. Use Qt Test through CTest.
- Add GitHub Actions jobs on macOS and Windows. Build the app, run tests and retain logs. Document verified commands and prerequisites in the README.

### Source organization

Create directories as their first files land. Keep shared behavior in C++ and expose state and commands to QML.

| Path | Responsibility |
| --- | --- |
| `src/app/` | Startup, file-open requests, session lifetime and shutdown |
| `src/core/` | Selection, viewport geometry, overlay visibility and playback |
| `src/imaging/` | Decoding, metadata, color conversion, thumbnails and cache budgets |
| `src/models/` | Album, selection and favorites exposed to views |
| `src/ui/` | Qt Quick views and reusable QML controls |
| `src/platform/macos/`, `src/platform/windows/` | Objective-C++ and Win32 integration where Qt needs platform support |
| `scripts/macos/` | Scripts that package, sign and reset the Mac app |
| `resources/`, `tests/`, `packaging/` | Application assets, unit and integration tests, distribution files |

**Pass when** a clean checkout builds a launchable window on each OS and both jobs run a core test. Record the exact Qt, compiler and OS versions.

## 2. Prove desktop presentation and restoration

- Create a frameless Qt Quick window on the active display. Layer a translucent backdrop, a full-window image surface and controls that can fade independently. Leave other screens unchanged. Keep the viewer borderless in both fit modes.
- Start with one local JPEG through a file-open event on macOS or a launch argument on Windows. Use [the sample sunset](prototype/photos/IMG_2845.jpg) for initial testing. Close on Esc or a click on the dimmed desktop. Exclude control clicks, dialogs and drag releases. Restore focus and terminate the application on close.
- On macOS, keep the current Space and [auto-hide the Dock and menu bar](https://developer.apple.com/documentation/appkit/nsapplication/presentationoptions-swift.struct) while active. On Windows, test a display-filling window with both fixed and auto-hidden taskbars. Keep system preferences intact. Restore temporary presentation state on deactivation, close or quit.

**Pass when** opening, switching apps, resuming and closing work on both desktops. Exercise a second display and disconnect it while the viewer is active. Check that controls remain reachable, the desktop returns to its previous state and no viewer process survives closing.

## 3. Implement decoding, zoom and rendering

- Start with JPEG, PNG and BMP using [QImageReader](https://doc.qt.io/qt-6/qimagereader.html). Apply EXIF orientation once, preserve source dimensions and keep session rotation separate. Decode a display-sized preview off the UI thread. Request more detail as zoom increases. Replace preview pixels without changing the image transform.
- Package and test the TIFF plugin. For HEIC, prefer libheif and fall back to the [Apple system support exposed by Qt](https://doc.qt.io/qt-6/qtimageformats-index.html). On Windows, probe the [WIC HEIF decoder](https://learn.microsoft.com/en-us/windows/win32/wic/heif-codec) with a real file. If unavailable, explain which codec is missing and keep browsing functional. Test installed and missing codec configurations.
- Verify AVIF, WebP, GIF and APNG decoding with packaged builds on each target. Fill gaps in available plugins with tested decoders. Check automatic animation playback, frame timing and cancellation on navigation.
- Validate LibRaw against representative camera files. Fully decode the selected RAW image off the UI thread, even at fit. Embedded thumbnails may populate the filmstrip. Verify fine detail against a full decode and record supported camera models.
- Honor embedded ICC profiles and use sRGB for untagged images. Validate a tagged wide-gamut image and an untagged image against a color-managed reference on both systems.
- Compute fit, pointer-anchored zoom, rotation and pan limits in a pure viewport calculation. Keep the prototype's 100% convention of one source pixel per logical display unit. Use the [device pixel ratio](https://doc.qt.io/qt-6/highdpi.html) for decode resolution and rendering. Recheck on Retina, fractional Windows scaling and mixed-density displays.

### Overlay behavior

Use native menus on macOS. Build the Windows header and bottom tools as separate QML items above a single full-window photo surface. Give the overlay controller a testable idle timer. Hidden controls must pass pointer input through to the photo.

| State | Expected behavior |
| --- | --- |
| Fit | Reserve space for controls and cap initial scale at 100%. Fade after two idle seconds, even with the pointer resting on a control. Keep controls visible during a press, keyboard focus and open menus. |
| Zoom past fit | Immediately pass input through to the photo and fade the controls out. Let the photo extend behind every control. Preserve aspect ratio and keep a draggable portion of the photo clear of the controls. |
| Top or bottom edge | Reveal the macOS menu bar or Windows header at the top, and the filmstrip and tools at the bottom. Start the bottom reveal zone 18 logical units above the filmstrip. Allow 16 logical units of reverse movement before hiding the controls. |
| Left or right edge | Leave the photo unobstructed. Place Previous and Next beside Play in the bottom controls. |
| Pan or return to center | Hide controls and pass input through to the image. Control visibility never changes the image transform. |
| Return to fit | Restore the fitted layout for the current rotation and window size. |

**First interaction review.** At 97% zoom in a 1,727 × 997 logical window, the sample sunset must cover all four corners. Reveal each edge independently, return to center and assert identical scale and position throughout. Repeat after panning, then return to fit. Compare with the reference screenshots in both fit modes on both systems.

## 4. Browse folders and manage memory

- Show the requested file immediately. Enumerate supported images in its folder without descending into subfolders. Preserve selection by stable identity while loading or sorting. Default to natural filename order. Stop manual navigation at either boundary across buttons, keys, swipes and wheel events.
- Show RAW and JPEG files separately by default. When grouping is enabled, retain each file's identity and show the exact file targeted by Save or Delete.
- Use a bounded worker pool with Qt Concurrent or QThreadPool. Prioritize the selected photo and visible thumbnails. Adapt neighboring image preloads to memory pressure and travel direction. Cancel obsolete work and reject late results.
- Budget decoded memory and GPU textures. Limit concurrent large decodes. Persist thumbnails in a bounded local disk cache. Invalidate entries after source changes or deletion. Test cold and warm loads, stale entries and recovery from cache corruption.
- Store favorites in a local SQLite database independent of the disposable thumbnail cache. Verify favorites survive process termination, cache clearing and reopening.
- Show a retryable error for unreadable photos. Keep navigation responsive and release resources when the session ends.

**Pass when** a 1,000-image folder opens without waiting for the filmstrip. Reverse direction rapidly, then confirm the photo, filename, selection and counter agree. Test duplicate names, portraits, large files, corrupt data, revoked access and deleted files.

## 5. Complete the Qt Quick interface

Use one session model for the grid, [filmstrip](prototype/previews/toolbar-preview.png), photo and commands. Start with the [prototype controls](prototype/README.md). Add minimal platform-style preferences for sorting, RAW pairing and slideshow options.

| Area | Acceptance check |
| --- | --- |
| Navigation | Arrow keys, touchscreen swipes at fit, buttons and filmstrip clicks change photos. Scrolling over thumbnails steps through images. Trackpad momentum during a pan cannot change selection. |
| Viewing | Wheel, pinch and +/− zoom. Mouse drag moves the photo at any zoom level. Double-click toggles fit and 100%. Keys 0 and 1 select those modes directly. |
| Library | G switches grid and viewer. T toggles the strip. Keep selection visible. H toggles a star. Handle empty favorites and removal of the last favorite. |
| Details | I shows file information, camera, lens, ISO, aperture, shutter speed and GPS when present. Handle missing metadata gracefully and keep GPS data local. |
| Rotation | R and Shift-R rotate visually. Save writes explicitly. Verify original hashes after viewing, unsaved rotations and failed saves. |
| Delete | Confirm the exact file before moving it to Trash or Recycle Bin. Keep the file and selection intact on cancel or failure. |
| Presentation | F switches between fitting the photo between the controls and fitting it to the whole screen. Space toggles a slideshow with configurable interval, shuffle and repeat. Start with the prototype's four-second interval. Pause on deactivation and disable playback for a single image. |
| Entry and exit | O and the platform Open shortcut invoke the picker. ? shows shortcuts. Esc dismisses a panel, stops playback, leaves the grid or closes the viewer, one action per press. |

For each writable format, test a safe replacement on disposable copies and verify orientation, color profile and metadata after reopening. Disable Save with an explanation where a safe write is unavailable. Never silently convert RAW files or flatten animated images. Test deletion on a volume without trash support and verify there is no permanent deletion fallback.

**Pass when** keyboard-only use works, VoiceOver and Narrator announce controls and selection, reduced-motion settings suppress fades, and resizing preserves access to all actions.

## 6. Integrate with Finder and File Explorer

- Route startup arguments, subsequent open requests, file pickers and drops through the same session logic. Queue early requests until the UI is ready. Forward subsequent launches to the single running instance, including during startup. Replace the current selection and discard obsolete loads. Verify simultaneous opens leave one process.
- **macOS** — Declare supported document types as a viewer and handle file-open events. Test [sandbox access](https://developer.apple.com/documentation/security/accessing-files-from-the-macos-app-sandbox) for viewing, saving and trashing. Request additional access only for explicit actions. Offer a containing-folder picker if sibling access is unavailable. Cancel keeps the current image open.
- **Windows** — Test Open With registration on a development machine. Test quoted paths, spaces, Unicode names and multiple files. Verify that cleanup removes only ShotView's registration. Leave the user's default app choices intact.

**Pass when** cold launch, warm open, launch during loading and reopen after close all select the requested photo on each OS. Test Dock and taskbar placement, app switching, sleep and wake.

## 7. Verify correctness and performance

- Automate viewport math, edge priority, idle timers, sorting, navigation boundaries, cache eviction, favorites persistence, playback and stale-result rejection. Test the [13 sample photos](prototype/photos/) plus dedicated orientation, color, TIFF, HEIC and failure fixtures.
- Run release builds on an Apple silicon Mac and a Windows x64 PC with local SSDs. Measure from open request to first visible image and from navigation input to the correct displayed frame. Measure full RAW decoding separately from JPEG preview latency. Report cold and warm results separately.
- **Proposed targets** — Across 30 warm opens of a 2,000-pixel JPEG per platform, aim for a 95th percentile under 500 ms. For 100 cached transitions aim for a 95th percentile under 100 ms. Record frame stalls, peak memory and cache use while repeatedly browsing a large folder and zooming a 48 MP photo.

**Pass when** test results are recorded for both systems, memory stabilizes across repeated runs, and performance misses are investigated and resolved or documented for review.

## 8. Validate local desktop builds

- Use [Qt's QML deployment tooling](https://doc.qt.io/qt-6/qt-generate-deploy-qml-app-script.html) from CMake. Check QML imports, platform plugins, SQLite, image handlers and runtime dependencies on clean machines. Exclude prototype and test assets.
- Run the full viewing workflow offline with update checks disabled. Confirm playback, metadata, favorites and file actions work without network access. Verify no photos or GPS data leave the device.
- Keep product licensing, public packaging, signing and update delivery decisions for a later distribution review. Track [Qt](https://doc.qt.io/qt-6/licensing.html) and third-party licensing considerations alongside dependencies.

**Development milestone** — Local builds on all three hardware targets pass the same core viewing checks and their respective desktop integration tests. Record platform differences and known limitations in the README. Move durable design decisions into `docs/` and retire this temporary plan when implementation is complete.
