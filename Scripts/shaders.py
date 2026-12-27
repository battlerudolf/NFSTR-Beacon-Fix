"""Rebuild flares.h from flare.hlsl using the Windows shader compiler."""
import ctypes as c
from pathlib import Path

ROOT = Path(__file__).resolve().parent
# Byte lengths and SHA-256 fingerprints of the stock red and blue shaders.
PROFILES = {
    'ps_5_0': (2096, 'd1865f03bbdf511aae40609a9f075b4ee93429505d4808060d99b843a8b79dea',
               '3f36a683541cf05b185a68726be6f25a7b6e870d39776a48f0b82d9ba758feb2'),
    'ps_4_1': (1732, '15d7490ba6eec7e15217b035241458e8c63bcfa09b854e66d6fa8e505e384d03',
               'e78c08f58cc334def1e91e1f6a87c85746ce4e61c23884c841bce4c2e60d2891'),
}


def take(blob):
    if not blob:
        return b''
    p = c.c_void_p
    methods = c.cast(blob, c.POINTER(c.POINTER(p)))[0]
    try:
        address = c.WINFUNCTYPE(p, p)(methods[3])(blob)
        size = c.WINFUNCTYPE(c.c_size_t, p)(methods[4])(blob)
        return c.string_at(address, size)
    finally:
        c.WINFUNCTYPE(c.c_ulong, p)(methods[2])(blob)


def compile_flare(model, blue):
    source = (b'#define BLUE\n' if blue else b'') + (ROOT / 'flare.hlsl').read_bytes()
    p = c.c_void_p
    compile_fn = c.WinDLL('d3dcompiler_47.dll').D3DCompile
    compile_fn.argtypes = [p, c.c_size_t, c.c_char_p, p, p, c.c_char_p,
                           c.c_char_p, c.c_uint, c.c_uint, c.POINTER(p), c.POINTER(p)]
    compile_fn.restype = c.c_long
    out, err = p(), p()
    hr = compile_fn(source, len(source), None, None, None, b'main', model.encode(),
                    0, 0, c.byref(out), c.byref(err))
    data, message = take(out), take(err)
    if hr or data[:4] != b'DXBC' or len(data) != int.from_bytes(data[24:28], 'little'):
        raise RuntimeError(message.decode('utf8', 'replace'))
    return data


def array(data):
    return '{' + ','.join(map(str, data)) + '}'


def main():
    output, cases = [], []
    for model, (size, red, blue) in PROFILES.items():
        for color, sha in [('red', red), ('blue', blue)]:
            name = color + '_' + model
            code = compile_flare(model, color == 'blue')
            output.append(f'static const BYTE {name}[]={array(code)};')
            cases.append(f'{{{size},{array(bytes.fromhex(sha))},{name},sizeof({name}),"{name}"}}')
    output.append('static const Flare replacements[]={\n' + ',\n'.join(cases) + '\n};')
    (ROOT / 'flares.h').write_text('\n'.join(output) + '\n', encoding='ascii')


if __name__ == '__main__':
    main()
