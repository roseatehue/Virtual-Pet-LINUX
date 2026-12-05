# assets/

Original pictures for the virtual pet. These are the **source images only**. The ESP32 never reads them; they are converted into C arrays (see `tools/` and `firmware/pet/`) and the arrays are what the device uses.

## Files

| File | What it is | Role in the project | Becomes |
|---|---|---|---|
| `chick.png` | Cartoon chick, yellow body, pink comb | The pet character shown on the pet screen | `firmware/pet/chick.h` |
| `icecream.png` | Ice cream cone, pink and green scoops | Food option for the eating animation | `firmware/pet/icecream.h` |
| `burger.png` | Cartoon burger with cheese | Food option for the eating animation | `firmware/pet/burger.h` |
| `ball.png` | Colourful beach ball | Toy used in the play (bouncing ball) animation | `firmware/pet/ball.h` |

## Rules for any image placed here

The converter (`tools/sprite2h.py`) needs these to work well:

- PNG (JPEG also opens, but PNG keeps edges cleaner).
- A plain white, or nearly white, background that touches all four corners of the picture. The converter finds the background by filling inward from the four corners.
- One subject, roughly centred. The converter shrinks it to fit a 40x40 pixel box and keeps its proportions.
- White *inside* the subject (eye shines, highlights) is fine and is kept.
- Thick outlines and simple shapes survive the shrink best, because the final sprite is only 40x40 pixels.

## How to replace or add an image

1. Put the new PNG in this folder with a short lowercase name (for example `bone.png`).
2. Run the converter as described in `tools/README.md`.
3. Copy or generate the new `.h` file into `firmware/pet/`.

## Known issues

- `burger.png` has a light grey floor shadow under the burger. It is not part of the white background, so a small faint smudge remains below the burger in the final sprite. Cropping the shadow out of the PNG removes it.
- Source and licence of these images: **not recorded yet**. Add where each image came from (website, author, licence) before submitting or publishing the project.

## Results

Nothing is produced in this folder. The results of converting these images are in `tools/README.md` (conversion output) and `software-tests/README.md` (how they look in the window test).
