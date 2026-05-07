# Assets Guide

This project runs without external assets (vector/text fallback rendering, silent audio fallback),
but supports textures and sounds when files are placed under `/assets`.

## Expected filenames

### Pieces (`/assets/pieces`)
- `white_pawn.png`
- `white_knight.png`
- `white_bishop.png`
- `white_rook.png`
- `white_queen.png`
- `white_king.png`
- `black_pawn.png`
- `black_knight.png`
- `black_bishop.png`
- `black_rook.png`
- `black_queen.png`
- `black_king.png`

### Board (`/assets/boards`)
- `board.png` (optional full board texture)

### Sounds (`/assets/sounds`)
- `move.ogg`
- `capture.ogg`
- `check.ogg`
- `game_end.ogg`

### Fonts (`/assets/fonts`)
- `Inter-Regular.ttf` (preferred)
- `NotoSans-Regular.ttf` (supported fallback)

---

## Suggested asset sources

### Board textures (at least 2)
1. OpenGameArt board textures (various licenses, per pack):
   - https://opengameart.org/
2. Wikimedia Commons wood/board texture images (license varies by file):
   - https://commons.wikimedia.org/

Fallback if links change:
- Search mirrors on itch.io free assets (verify license per asset).

### Piece sets (at least 2)
1. Wikimedia Commons SVG chess pieces (public-domain/compatible sets available):
   - https://commons.wikimedia.org/wiki/Category:SVG_chess_pieces
2. Lichess piece themes (open-source project assets, verify theme-specific licensing/attribution):
   - https://github.com/lichess-org/lila/tree/master/public/piece

Fallback if links change:
- OpenGameArt chess piece packs (check each pack license).

### Sound effects (at least 2)
1. Freesound (many CC0/CC BY options):
   - https://freesound.org/
2. Pixabay sound effects (license terms on site):
   - https://pixabay.com/sound-effects/

Fallback if links change:
- OpenGameArt audio packs.

---

## License / attribution notes
- Prefer CC0 assets when available (no attribution required).
- For CC BY assets, attribution is required in your project credits/readme.
- Always verify the exact license on each individual asset file page before use.

## Theme palette (Lichess-inspired)
- Light squares: `#F0D9B5`
- Dark squares: `#B58863`
- Last move highlight: `#F7EC74`
- Legal destination highlight: `#8BC34A`
- Selected square highlight: `#64B5F6`
- Check highlight: `#E57373`
- App background: `#262421`
- Panel background: `#312E2B`
