# Changing the panel and HUD

The card interface is a Korean Windows GDI overlay. The MCM pages configure it but do not draw it. All positions below are logical pixels before scaling.

## Where to edit

| File or method | Responsibility |
| --- | --- |
| `src/ui.h` · `Panel::draw` | 1440 × 810 canvas, category and filter rail, 9 visible rows, details, five presets and equipment |
| `refresh`, `choose`, `focusRow` | Filter/sort indexes, selection and scroll window |
| `Panel::action`, `input`, `mouse` | Keyboard edges, mouse deltas, wheel, search and preset names |
| `drawDraft`, `draftAction` | Choice widths, selection, confirmation, rerolls, management dialogs and feedback |
| `render`, `Surface`, `releaseGraphics` | Layered window, GDI resources, scaled caches, cursor and toast |
| `src/icons.h` | Original 40 × 40 line drawings reused across the pool |
| `src/effects.h` · `show` | One notification at a time with a monotonic start time |
| `src/settings.h` and `resources/MCM` | User scaling, text, opacity, location, motion and notification duration |

## Example changes

**Move or resize list rows.** The list begins around (240, 110) with a 54-pixel step. Change the rectangle, selection stripe and button positions in `draw`. Update the matching bounds and division in `action` and the scrollbar and page size in `focusRow`, `refresh` and wheel handling. Check the case of zero results and the final partial page.

**Restyle cards.** Edit group colors and text styles close to the drawing code. Keep the selection, favorite, locked, equipped and drawback labels legible without color. `label` caches fonts by family, weight and size, with 64 size slots. Expand the bounds before using larger sizes. Select the original GDI object back into its DC before releasing a drawing object.

**Adjust the draft.** Keep `drawDraft` and `draftAction` in sync. Both derive card widths from the number of actual offers. Test 1, 2, 3, 4 and 5 choices. Do not call `take` while drawing. A player must still confirm. Cancel and reload should preserve the choice.

**Change a toast.** Its independent source is 560 × 65. Placement and opacity animation use elapsed real milliseconds in `render`. No extra timer is needed. Avoid resizing or animating the full panel on every mouse move.

## Ownership and tests

The interactive path verifies that the game is focused, renders a first frame, checks composition and acquires the input layer before incrementing the pause counter. Retain the preview fallback. Every close must release only the layer and pause contribution this panel owns. Never hold a menu open after focus or ownership loss.

Use `invalidate` when text or state changes. The cached layer permits cursor-only updates. `compose` is used by the test harness and does not replace the live `render` path. See [BUILD.md](../BUILD.md) for synthetic previews and the disposable window test. Next check a real borderless game at multiple resolutions and DPI settings, then switch windows and reopen the Pip-Boy.
