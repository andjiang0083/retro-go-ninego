# Chinese (Simplified) Localization for Retro-Go

**Date**: 2026-06-17
**Author**: Hermes Agent
**Applies to**: Retro-Go ESP32-S3-Touch-LCD-1.54

## Overview

Retro-Go already has a working i18n framework (`rg_localization.h/c`, `translations.h`)
with English, French, and German. This plan adds Simplified Chinese (ZH).

There are **three independent work packages**, each tracked separately:
1. Translation data (`translations.h` + `rg_localization.h`)
2. Chinese bitmap font (font generation)
3. Font registration and default

## Package 1 — Translation Data

### Files to modify

| File | Change |
|------|--------|
| `components/retro-go/rg_localization.h` | Add `RG_LANG_ZH` to enum |
| `components/retro-go/translations.h` | Add `[RG_LANG_ZH] = "中文"` in language_names; add `[RG_LANG_ZH]` lines for every entry |

### Enum change (rg_localization.h, lines 8-16)

```c
typedef enum
{
    RG_LANG_EN = 0,
    RG_LANG_FR,
    RG_LANG_DE,
    RG_LANG_ZH,   // Simplified Chinese

    RG_LANG_MAX
} rg_language_t;
```

### Language name (translations.h, lines 3-7)

```c
static const char *language_names[RG_LANG_MAX] = {
    [RG_LANG_EN] = "English",
    [RG_LANG_FR] = "Francais",
    [RG_LANG_DE] = "Deutsch",
    [RG_LANG_ZH] = "中文",
};
```

### Translation entries

There are **186 unique English strings** in the translations array. Each needs a
`[RG_LANG_ZH] = "..."` line added. The translated strings (Simplified Chinese)
are provided in the implementation section below.

Key translation notes:
- Keep `%s`, `%d`, `\n` format specifiers exactly as in the English version
- Keep technical names unchanged: CRC32, NES, SN76489, YM2612, Z80, BIOS, SRAM, SSID, PVM, NTSC
- Use full-width punctuation as appropriate (Chinese-style colon, comma, period)
- Keep it short — text must fit on a 240x240 pixel screen

## Package 2 — Chinese Bitmap Font

### Current fonts
Retro-Go includes 5 bitmap fonts, none with CJK glyphs:
- DejaVu12.c, DejaVu15.c
- VeraBold11.c, VeraBold14.c
- basic8x8.c

### Approach

Generate a subset CJK bitmap font containing **only the Chinese characters that
appear in the translations**. This avoids the multi-MB overhead of a full CJK font.

**Required tooling:**
- Project's own `tools/font_converter.py` — TTF → C bitmap font converter
- A free Chinese TTF font: `wget` Noto Sans SC (Google Fonts) or use system font

**Character set size estimate:**
- Only the Chinese characters actually used in translations
- Estimate: ~300-400 unique CJK chars (most UI strings translate to ~10-20 chars each)
- Plus all Latin chars (32-126, 160-255) for mixed strings
- Memory impact: ~15-20KB for glyph data vs. ~2-5MB for full CJK

**Font size:**
- DejaVu12 is 12px, VeraBold11 is 11px — 240x240 screen
- Chinese text at 12px is the minimum legible size
- Recommend: **12px** to match DejaVu12 / VeraBold11

**Procedure:**
1. Download Noto Sans SC (or use WenQuanYi Micro Hei if available)
2. Extract all unique CJK characters from the translations
3. Run `python3 tools/font_converter.py` to generate the .c file
4. Place the generated file in `components/retro-go/fonts/`

## Package 3 — Font Registration

### Files to modify

| File | Change |
|------|--------|
| `components/retro-go/fonts/fonts.h` | Add extern, RG_FONT enum entry, and registry pointer for the new CJK font |

### Font registry (fonts.h)

```c
extern const rg_font_t font_NotoSansSC12;

typedef enum {
    RG_FONT_BASIC_8,
    RG_FONT_BASIC_12,
    RG_FONT_BASIC_16,
    RG_FONT_DEJAVU_12,
    RG_FONT_DEJAVU_15,
    RG_FONT_VERA_11,
    RG_FONT_VERA_14,
    RG_FONT_CJK,          // <-- new
    RG_FONT_MAX,
} rg_font_enum_t;

static const rg_font_t *fonts[RG_FONT_MAX] = {
    ...
    [RG_FONT_CJK]    = &font_NotoSansSC12,
};
```

### Default font (config.h)

Default font `RG_FONT_DEFAULT` stays as VeraBold11 (for system UI). The CJK font
is auto-selected when user switches language to Chinese via the settings menu.

## Implementation Order

1. Package 1 (translation data) — pure text, no build req'd
2. Package 2 (font generation) — needs TTF download + converter tool
3. Package 3 (font registration) — links everything together

## Verification

1. Build: `rg_tool.py install --target esp32-s3-touch-lcd-1.54 --port /dev/cu.usbmodemXXXX --baud 921600`
2. Boot and navigate to Settings → Language
3. Select "中文"
4. Verify all menu text displays in Simplified Chinese
5. Verify Chinese text is readable on the 240x240 display
6. Fallback: any untranslated string should display in English (handled by rg_gettext)

## Rollback

All changes are git-tracked. Rollback by reverting the localization commit(s):

```bash
git revert HEAD
```
