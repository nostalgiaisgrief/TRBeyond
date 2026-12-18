"""Array and count encodings used by the PS1 converters."""
import struct
from ..binary import Reader


def pack(fmt, *values):
    return struct.pack('<' + fmt, *values)


def counted(data, width=1, short=False):
    return pack('H' if short else 'I', len(data) // width) + data


class PSReader(Reader):
    read = Reader.unpack

    def block(self, width, short=False):
        return self.take(self.number(2 if short else 4), width)
