# Camera vector catalog

`work/camera-database/catalog.csv` lists 3,860 cameras from the pinned upstream snapshot described in `work/camera-database/SOURCE.md`. It does not cover every camera or every 2026 release. That folder is git-ignored: a fresh checkout gets the files from git history, with `git show 4169dd4:assets/cameras/database/catalog.csv`. Its IDs are lowercase manufacturer/model slugs; they identify records in this snapshot, not verified EXIF names. The `aliases_as_recorded` field preserves upstream text, so check an alias before relying on it.

## Drawings

Each camera gets its own drawing, made from a front-on photo of that model and saved as `assets/cameras/<catalog ID>.svg`. `assets/cameras/SOURCES.md` records each photo, its author and its licence. Clear those rights before distribution.

The app finds a drawing by its file name, so the next build picks up a new SVG without another step. Names a camera writes that differ from its drawing, such as `Canon EOS Kiss X80` for `canon/eos-1300d`, go in `assets/cameras/names.tsv`: drawing, tab, model.

Name a new Panasonic Lumix file with the `dc-` or `dmc-` its model has, as in `panasonic/lumix-dc-g9` for `DC-G9`. Without it the app doesn’t find the drawing, unless `names.tsv` lists the model.

`assets/cameras/generic.svg` shows no camera in particular and stands in for every camera without a drawing.

The `camera-vector` skill in `.agents/skills/camera-vector/` describes how to draw, check and accept one.

## Retired Flickr matching

An earlier set, in the same folder, copied or mapped Flickr's camera icons. It was removed on 31 December 2026 because many cameras shared one icon and Flickr's [terms of use](https://www.flickr.com/help/terms) restrict derivative works of its site graphics. The `reference_status` column in the catalog and `work/camera-database/reference-candidates.csv` are left over from that work and say nothing about the current drawings.
