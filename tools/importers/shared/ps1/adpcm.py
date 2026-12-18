"""Decode PlayStation SPU ADPCM blocks to mono WAV at the requested rate."""
import struct
from ..audio import wav_bytes


def adpcm(data, rate=11025):
    coefficients = ((0, 0), (60, 0), (115, -52), (98, -55), (122, -60))
    previous = older = 0
    pcm = bytearray()
    if len(data) % 16:
        raise ValueError('Unaligned SPU sample')
    for offset in range(0, len(data), 16):
        shift = data[offset] & 15
        predictor = data[offset] >> 4
        if predictor > 4 or shift > 12:
            raise ValueError('Invalid SPU ADPCM predictor')
        c, d = coefficients[predictor]
        for byte in data[offset + 2:offset + 16]:
            for nibble in (byte & 15, byte >> 4):
                signed = nibble if nibble < 8 else nibble - 16
                predicted = (previous * c + older * d + 32) >> 6
                value = max(-32768, min(32767, ((signed << 12) >> shift) + predicted))
                older, previous = previous, value
                pcm += struct.pack('<h', value)
        if data[offset + 1] & 1:
            break
    return wav_bytes(pcm, 1, rate)
