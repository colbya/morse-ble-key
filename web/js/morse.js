export const SYMBOL_NAMES = ['dit', 'dah', 'intra-char gap', 'char gap', 'word gap'];

export function symbolName(s) {
    return SYMBOL_NAMES[s] ?? `unknown(${s})`;
}

export function symbolGlyph(s) {
    switch (s) {
        case 0: return '.';
        case 1: return '-';
        case 2: return '';
        case 3: return ' ';
        case 4: return ' / ';
        default: return '?';
    }
}
