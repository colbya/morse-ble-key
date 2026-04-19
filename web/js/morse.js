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

export const ENCODE = {
    'A': '.-',     'B': '-...',   'C': '-.-.',   'D': '-..',
    'E': '.',      'F': '..-.',   'G': '--.',    'H': '....',
    'I': '..',     'J': '.---',   'K': '-.-',    'L': '.-..',
    'M': '--',     'N': '-.',     'O': '---',    'P': '.--.',
    'Q': '--.-',   'R': '.-.',    'S': '...',    'T': '-',
    'U': '..-',    'V': '...-',   'W': '.--',    'X': '-..-',
    'Y': '-.--',   'Z': '--..',
    '0': '-----',  '1': '.----',  '2': '..---',  '3': '...--',
    '4': '....-',  '5': '.....',  '6': '-....',  '7': '--...',
    '8': '---..',  '9': '----.',
};

export function encode(ch) {
    return ENCODE[ch.toUpperCase()] ?? null;
}
