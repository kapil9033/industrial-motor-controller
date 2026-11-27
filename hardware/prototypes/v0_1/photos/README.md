# Bench photo record — 2026-11-26

Original images were supplied during hardware setup and visually reviewed, but **binary photographs have not yet been uploaded to this repository**. To avoid broken links or false evidence claims, add the four supplied photographs at the paths below as part of the review before merging.

| Target filename | Photo content | Observed / limitations |
|---|---|---|
| `bench-overview.jpg` | Stacked Nucleo/IHM08M1 with motor and power leads | Shows wiring layout; cannot prove connector polarity |
| `inverter-detail.jpg` | J1, J16, J3, board components | Clear view of exposed alligator clips at J1; jumper positions not conclusively identifiable |
| `jesverty-supply.jpg` | Jesverty bench supply front panel | Front panel dark; does not verify programmed current/voltage limits |
| `stack-and-jumpers.jpg` | Nucleo stack and jumper area | Board assembled; labels partly obscured |

**Important:** These are `as-found` images from before the power-lead correction. Do not depict them as final approved installation photographs.

## Capturing corrected evidence

- Photograph J1 with securely terminated leads and readable +VIN/GND markings.
- Photograph J9 open and jumper IDs JP1/JP2/JP3/J5/J6 readable.
- Photograph J3 and motor harness labels/pin-1 marker.
- Photograph motor fixture, emergency power removal and optional fuse.
- Avoid posting serial numbers or private information if making the repository public.

Once uploaded, embed in `../README.md` with Markdown relative paths. Never infer electrical correctness from visual confirmation alone.

## How to add the supplied photos locally

Copy four photographs to the filenames above, then:

```sh
git add hardware/prototypes/v0_1/photos/*.jpg
git commit -m "docs(hw): attach as-found hardware photos"
git push
```
