"""Read the PC campaign in SCRIPT.DAT order, retaining the source TRCs."""
import re
import struct

from importers.shared.manifest import check_cancel
from .inventory import export_inventory
from .geometry import export_rooms, export_items
from .scene import load
from .player import export_player
from importers.shared.executable import exe_data


def campaign_records(script):
    count, files = script[9:11]
    size, length = struct.unpack_from('<HH', script, 12)
    start = 56 + files * 2
    end = start + size
    offsets = struct.unpack_from(f'<{count}H', script, end) + (length,)
    commands = end + count * 2
    # The retail script also has a title, a VCI cutaway and three test entries.
    for slot in (*range(1, 13), 14):
        record = script[commands+offsets[slot]:commands+offsets[slot+1]]
        if len(record) < 7 or record[-7] != 0x81 or record[-1] != 0x83 or record[-3] >= files:
            raise ValueError(f'Unexpected Chronicles level command {slot}')
        index = struct.unpack_from('<H', script, 56 + 2 * record[-3])[0]
        name = script[start+index:end].split(b'\0', 1)[0].decode('ascii').upper().replace('\\', '/')
        if not re.fullmatch(r'DATA/[A-Z0-9_]+', name):
            raise ValueError('Invalid Chronicles level path')
        yield name + '.TRC', record


def campaign(script):
    for name, _ in campaign_records(script):
        yield name


def import_levels(disc, stage, cancel, authority):
    entries = {e['path'].upper(): e for e in disc.walk(*disc.root)}
    def read(name):
        if name not in entries:
            raise ValueError(f'Missing Chronicles asset {name}')
        e = entries[name]
        return disc.read(e['sector'], e['size'])

    cache = stage / 'CACHE' / 'LEVELS'
    cache.mkdir(parents=True)
    (stage / 'DATA').mkdir(exist_ok=True)
    # Original sine/cosine and angle lookup tables.
    (cache / 'angles.bin').write_bytes(exe_data(authority, 0x50b46c, 16384) +
                                       exe_data(authority, 0x50a448, 4130))
    language = read('ENGLISH.DAT')
    records = list(campaign_records(read('SCRIPT.DAT')))
    names = [name for name, _ in records]
    for number, name in enumerate(names, 1):
        check_cancel(cancel)
        path = stage / name
        path.write_bytes(read(name))
        level = load(path)
        if sum(item[0] == 0 for item in level['items']) != 1 or len(path.stem) > 15:
            raise ValueError(f'Invalid campaign level {name}')
        export_player(level, cache / f'{number:02}.skin', authority)
        inventory = export_inventory(records[number-1][1], language, authority, cache / f'{number:02}.inv')
        export_items(level, cache / f'{number:02}.items', inventory)
        export_rooms(level, cache / f'{number:02}.bin')
    (cache / 'index.bin').write_bytes(b'T5I1' + b''.join(
        name[5:-4].encode('ascii').ljust(16, b'\0') for name in names))
