#!/usr/bin/env python3
"""Replace FR with ZH in translations.h, removing duplicate ZH entries."""
import re

with open('components/retro-go/translations.h') as f:
    content = f.read()

# Fix language_names
content = content.replace(
    '''static const char *language_names[RG_LANG_MAX] = {
    [RG_LANG_EN] = "English",
    [RG_LANG_FR] = "Francais",
    [RG_LANG_DE] = "Deutsch",
    [RG_LANG_ZH] = "中文",
};''',
    '''static const char *language_names[RG_LANG_MAX] = {
    [RG_LANG_EN] = "English",
    [RG_LANG_ZH] = "中文",
    [RG_LANG_DE] = "Deutsch",
};'''
)

# Replace FR with ZH
content = content.replace('[RG_LANG_FR]', '[RG_LANG_ZH]')

# Now each {} block has TWO [RG_LANG_ZH] lines. Remove the second one.
lines = content.split('\n')
result = []
in_block = False
zh_seen_in_block = False
de_seen_in_block = False

for line in lines:
    if '{' in line and not in_block and 'translations' not in line:
        in_block = True
        zh_seen_in_block = False
        de_seen_in_block = False
        result.append(line)
    elif '}' in line and in_block:
        in_block = False
        result.append(line)
    elif in_block and '[RG_LANG_ZH]' in line:
        if zh_seen_in_block:
            continue  # skip second ZH in block
        zh_seen_in_block = True
        result.append(line)
    elif in_block and '[RG_LANG_DE]' in line:
        de_seen_in_block = True
        result.append(line)
    else:
        result.append(line)

content = '\n'.join(result)

with open('components/retro-go/translations.h', 'w') as f:
    f.write(content)

print(f'EN: {content.count("[RG_LANG_EN]")}')
print(f'ZH: {content.count("[RG_LANG_ZH]")}')
print(f'DE: {content.count("[RG_LANG_DE]")}')
print(f'FR: {content.count("[RG_LANG_FR]")}')
print(f'Total lines: {len(content.splitlines())}')
