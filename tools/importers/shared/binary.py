"""Bounded little-endian reads for level and asset converters."""
import struct


class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    # Earlier level converters also seek using the "at" cursor.
    @property
    def at(self):
        return self.pos

    @at.setter
    def at(self, value):
        self.pos = value

    def take(self, count, width=1):
        if self.pos < 0 or count < 0 or width <= 0 or count > (len(self.data)-self.pos)//width:
            raise ValueError('Truncated or oversized level section')
        start = self.pos
        self.pos += count * width
        return self.data[start:self.pos]

    def number(self, width=4):
        return int.from_bytes(self.take(width), 'little')

    def array(self, width, count_width=4):
        count = self.number(count_width)
        self.take(count, width)
        return count

    def unpack(self, fmt):
        return struct.unpack('<' + fmt, self.take(struct.calcsize('<' + fmt)))

    def count(self, fmt='H'):
        value, = self.unpack(fmt)
        if value > 10000000:
            raise ValueError('Unreasonable count')
        return value
