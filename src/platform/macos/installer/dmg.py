# dmgbuild settings: the drag-to-Applications window. Positions match dmg-background.svg.
import os.path

app = defines["app"]
installer = defines["installer"]

files = [app]
symlinks = {"Applications": "/Applications"}
icon = os.path.join(app, "Contents/Resources/ShotView.icns")
# dmgbuild adds dmg-background@2x.png for Retina displays.
background = os.path.join(installer, "dmg-background.png")
window_rect = ((240, 240), (720, 338))
icon_size = 112
text_size = 15
icon_locations = {"ShotView.app": (148, 138), "Applications": (572, 138)}
