# Camera vector catalog

`assets/cameras/database/catalog.csv` is a starting inventory derived from the pinned upstream snapshot described in `assets/cameras/database/SOURCE.md`. Its IDs are lowercase manufacturer/model slugs; they identify records in this snapshot, not verified EXIF aliases. The `aliases_as_recorded` field preserves upstream text, including region notes. Do not split, merge or treat aliases as verified without checking them. The catalog includes 3,860 records and does not cover every camera or every 2026 release.

`reference_status` records whether a specific photo-page asset has been reviewed; it does not establish permission to distribute it. This catalog is an inventory, not an EXIF lookup or a list of completed vectors. Pixel-identical status must be established against a recorded reference under documented rendering conditions.

## Initial reference audit

| Camera | Evidence | Current finding |
| --- | --- | --- |
| Canon EOS-1D X Mark II | [Flickr photo](https://www.flickr.com/photos/196133061@N07/55406420254/) | The displayed camera element identifies this model and points to a model-specific SVG. A reconstruction exists locally; it is not pixel-identical. |
| Canon EOS R5 and EOS R6 | [R5 photo](https://www.flickr.com/photos/192035898@N07/54266075042/) and [R6 photo](https://www.flickr.com/photos/197842252@N07/52732120808/) | Both displayed camera elements identify the model and point to `CanonEOS60D.svg`. The URL previously supplied for the R5 actually displays the R6. |
| Nikon Z 9 | [Flickr Camera Finder](https://www.flickr.com/cameras/nikon/z_9) | Model page found; no photo-page illustration has been inspected. |
| Sony A7 IV / ILCE-7M4 | [Flickr photo](https://www.flickr.com/photos/197773043@N06/55721301125/) and [Camera Finder](https://www.flickr.com/cameras/sony/ilce-7m4) | Camera Finder lists the photo under A7 IV; its displayed camera element says `Sony ILCE-7M4` and references `SonyA7.svg`. |

Do not infer the number of distinct illustrations from these examples. A Flickr reference may be a generic image, a model-specific vector or another asset. Record the displayed model, page, actual asset, crop and review outcome before grouping models. Closely reconstructed Flickr illustrations may be derivative; usage rights must be resolved before distributing them. No user photos need to be sent to Flickr for catalog or reference work.

## Mapping investigation

On 26 December 2026, an inspected Flickr photo page loaded a public [camera mapping module](https://combo.staticflickr.com/ap/build/hermes-2.0.0+1590877/exif-camera-map/exif-camera-map-min.js). It checks camera-name patterns in order, then falls back to a camera-type illustration or a generic illustration. Its asset names and patterns may change. The [verified EOS-1D X Mark II photo](https://www.flickr.com/photos/196133061@N07/55406420254/) used the `CanonEOSMarkII` SVG.

`assets/cameras/database/reference-candidates.csv` records an exploratory comparison between the module's 49 name patterns and each snapshot record's assumed name, constructed by prefixing the manufacturer unless already present. Python pattern matching is an approximation of JavaScript matching; Flickr's actual normalized name and camera type have not been established. The comparison produced **419 unverified pattern candidates across 17 candidate illustration names** and **3,441 unresolved entries**. An unresolved entry may still receive a type fallback on Flickr. These are leads for review, not verified page assets, unique-camera illustrations or permission to distribute artwork. Confirm each actual page element and its asset before using any result.

## Flickr usage limitation

Flickr's [terms of use](https://www.flickr.com/help/terms), sections 2 and 4, describe its site graphics and code as Flickr Materials and restrict derivative works, extraction and distribution without express prior written permission. The observations and local reconstructions above are research artifacts, not cleared distribution assets. Confirm applicable rights before further Flickr-derived production or distribution; the catalog's upstream camera metadata has separate provenance and licensing.

## Original illustration draft

The Sony A7 IV draft at `work/camera-vector-studies/sony/a7-iv.svg` is drawn with independent geometric paths, using a [front-view product photograph](https://www.popphoto.com/gear/sony-a7iv-mirrorless-camera-specs-features/) for the body and a generic lens. [Sony identifies ILCE-7M4 as the A7 IV](https://www.sony-asia.com/interchangeable-lens-cameras/products/ilce-7m4). The [verified Flickr photo page](https://www.flickr.com/photos/197773043@N06/55721301125/) uses `span.ui-illustration-camera` and references [SonyA7.svg](https://combo.staticflickr.com/ap/build/images/scrappy-camera-icons/SonyA7.svg). Rendered at 720 × 540 with Qt on transparent backgrounds, the draft and reference had 90,977 differing alpha pixels out of 388,800; thresholded ink overlap was 7.2%. The reference is a simplified generic Sony A7 illustration, while the draft follows the A7 IV body. The draft is not pixel-identical and has not been approved as a match.

A second independent draft, `work/camera-vector-studies/sony/a7-iv-v2.svg`, refines the grip, body controls and lens details while preserving the first draft. Compared with the same verified Flickr `SonyA7.svg` using Qt at 720 × 540 on transparent backgrounds, it had 91,780 differing alpha pixels out of 388,800, with 7.5% thresholded ink overlap. This is an unapproved quality study, not a pixel-identical match; the independent A7 IV body and the generic Flickr drawing differ in silhouette, scale and detail.

A separate reference study, `work/camera-vector-studies/sony/a7-iv-reference-study.svg`, reconstructs the generic Flickr Sony A7 design using geometric paths. Compared at 720 × 540 using Qt with transparent backgrounds, it differs from the Flickr reference in 27,405 of 388,800 alpha pixels; thresholded ink overlap is 82.4%. This study is not an exact match or an independently styled A7 IV illustration. It follows Flickr's artwork closely and is not cleared for distribution.

## Sony draft batch

The database snapshot contains 342 Sony models and no Sony alias entries; it does not include every current camera. Three independent drafts were prepared and rendered; none is approved or pixel-identical:

- `work/camera-vector-studies/sony/a7-iv-v3.svg`: based on a front-view A7 IV product reference. Against the verified Flickr SonyA7 image, Qt renders at 720 × 540 differ in 92,252 of 388,800 alpha pixels.
- `work/camera-vector-studies/sony/a1-ii.svg`: based on an [A1 II product reference](https://www.techbros.ae/products/sony-alpha-1-ii-mirrorless-camera-body). A [Flickr photo](https://www.flickr.com/photos/196847025@N03/55712517962/) displays ILCE-1M2 and references the same SonyA7 illustration used for the A7 IV. The draft differs in 92,797 of 388,800 alpha pixels at 720 × 540.
- `work/camera-vector-studies/sony/rx100-vii.svg`: based on an [RX100 VII product reference](https://ts2.store/en/optics/26779-sony-rx100-vii-sku-dscrx100m7abce3-4548736163683.html). [Sony identifies it as DSC-RX100M7](https://www.sony.co.nz/microsite/consumerpressreleases/articles/20190726_NZ_Sony_brings_new_level_of_power_to_premium_compact_camera_line-up_with_introduction_of_the_RX100_VII.pdf). Its Flickr photo-page illustration and pixel comparison remain unverified.

The pixel counts compare Qt renders on transparent backgrounds and do not establish visual quality or interchangeability. Do not treat the A7 IV and A1 II drafts as a match to Flickr or as representations of other models.

A second reference study, `work/camera-vector-studies/sony/a7-iv-reference-study-v2.svg`, fits the SonyA7 reference with geometric lens circles and body paths. Compared using Qt at 720 × 540 on transparent backgrounds, 25,926 of 388,800 alpha pixels differ and thresholded ink overlap is 89.2%. It is not pixel-identical, follows Flickr's design closely, and is not cleared for distribution. Other Sony models should not be marked matched on the basis of this study.

## Sony FX2 restart

The first Sony entry in the snapshot is `sony/fx2`. Flickr's [Camera Finder](https://www.flickr.com/cameras/sony/ilme-fx2) lists the model as `Sony ILME-FX2`; the catalog's alias field is empty, so the Finder identifier is a reference lead rather than a verified EXIF alias. An independently drawn draft is at `work/camera-vector-studies/sony/fx2.svg`, using a [front-view product photo](https://tkfoto.com.sg/products/sony-fx2-cinema-line-full-frame-camera) as a body reference and a generic lens. The SVG parses and renders. No displayed Flickr photo-page illustration was verified, so no pixel comparison or finished product asset is claimed.
