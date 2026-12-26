"""Check the standalone probes against DUNE.EXE function hashes, without distributing image bytes."""
import argparse
import hashlib
from pathlib import Path
import struct

# Function order in psx-probes.c, original VA, instruction count and IDB SHA-256.
PROBES = [
    (0x8001ec80, 19, '38511599a4df2450e74a0f10d8d2d7a7e8399ff6128b902bee6f38360fea1ef9'),
    (0x800205f8, 20, '32e3e1b55d3c39c3c30f4f8c5bfa3948fe8cd15b11d641e3e332bedb0d412036'),
    (0x80020db0, 20, '213ccbb56748bf8470a2666a8860cba4f483d19de316c6d9b42d39d05c3d8317'),
    (0x800241a0, 32, 'a217608b6057da53c89aaf699216f24b55a303b2278c4eabd4085bff6252e4ab'),
    (0x80026b10, 26, '09f03b3cf2dd783239b9c951f96d7f854554333710265a42c8a6a18fdf379332'),
    (0x8002951c, 31, '214745c75a957a1ea7c1cee7646faa8e5a688dbe4574423ddc35d358b79069dd'),
    (0x8002b7d4, 15, 'f65c02a9580074123959af3b1f3cf2fad5389f46e5c02d4e7137fcebacf8b27c'),
    (0x80032890, 18, '4a369b59774be099729ca242ec2cbefea00f25e92737063eef89b3bd9a3abd74'),
    (0x80044360, 79, '53dadfb61342c748729cc57ec038aaed948cd9b7850a2d72e82c453be0ded989'),
]


def verify(data):
    if data[:6] != b'\x7fELF\x01\x01' or struct.unpack_from('<HH', data, 16) != (1, 8):
        raise SystemExit('Expected a relocatable little-endian MIPS ELF32 object')
    table = struct.unpack_from('<I', data, 32)[0]
    stride, count, names = struct.unpack_from('<HHH', data, 46)
    headers = [struct.unpack_from('<10I', data, table + i * stride) for i in range(count)]

    def section(header):
        return data[header[4]:header[4] + header[5]]

    strings = section(headers[names])
    sections = {strings[h[0]:].split(b'\0', 1)[0]: section(h) for h in headers}
    code = bytearray(sections[b'.text'])
    # Resolve only the expected local jumps and zero-addend address pairs.
    symbols = next(h for h in headers if h[1] == 2)
    names = section(headers[symbols[6]])
    entries = list(struct.iter_unpack('<IIIBBH', section(symbols)))
    address = {b'buildingAttributes': 0x800EC3E0, b'gameMap': 0x800997C8, b'cellRows': 0x1F800200}
    offsets = {}
    offset = 0
    for va, words, _ in PROBES:
        offsets[va] = offset
        offset += words * 4
    jumps = {}
    for va, sites in ((0x800205F8, (20,)), (0x80044360, (96, 248))):
        for site in sites:
            jumps[offsets[va] + site] = va - offsets[va]
    seen = set()
    for pos, info in struct.iter_unpack('<II', sections[b'.rel.text']):
        name, _, _, flags, _, index = entries[info >> 8]
        symbol = names[name:].split(b'\0', 1)[0]
        kind = info & 255
        word = struct.unpack_from('<I', code, pos)[0]
        if kind == 4 and pos in jumps and flags == 3 and section(headers[index]) == sections[b'.text'] and word >> 26 == 2:
            word = (2 << 26) | ((word + jumps.pop(pos) // 4) & 0x03ffffff)
        elif kind in (5, 6) and symbol in address and index == 0 and not (word & 65535) and (symbol, kind) not in seen:
            seen.add((symbol, kind))
            value = address[symbol]
            word |= (value + 0x8000) >> 16 if kind == 5 else value & 65535
        else:
            raise SystemExit(f'Unexpected relocation at {pos:#x}')
        struct.pack_into('<I', code, pos, word)
    if jumps or len(seen) != 6:
        raise SystemExit('Missing text relocations')

    offset = 0
    failed = False
    for va, words, expected in PROBES:
        end = offset + words * 4
        matches = hashlib.sha256(code[offset:end]).hexdigest() == expected
        print(f'{va:#010x} {words:2} instructions', 'ok' if matches else 'different')
        failed |= not matches
        offset = end
    if failed or len(code) != (offset + 15) & ~15 or any(code[offset:]):
        raise SystemExit('Probe code or padding differs')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('object', type=Path)
    verify(parser.parse_args().object.read_bytes())
