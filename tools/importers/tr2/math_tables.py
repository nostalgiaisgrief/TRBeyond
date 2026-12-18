"""Reproduce TR2's integer trig tables; no original executable is required.

Every output byte is verified against tables in both the PC authority executable
and the PS1 executable. Hash checks guard against platform rounding differences.
"""
import hashlib
import math
import struct

def tables():
    result={
        'sine.bin':struct.pack('<1025h',*(round(math.sin(i*math.pi/2048)*16384) for i in range(1025))),
        'atan.bin':struct.pack('<8i',0,-16384,-65535,49152,-32768,16384,32768,-49152)+
                   struct.pack('<2049h',*(round(math.atan(i/2048)*32768/math.pi) for i in range(2049)))
    }
    expected={'sine.bin':'7ab24180344fed3b08e904a2299760d4e9222d69edaa29c944172326304fb4b7',
              'atan.bin':'529a946a91f4fdcfe04ac068c2b13088aa9053cdce7e0eb4dcfd6d8c18aec6a0'}
    for name,data in result.items():
        if hashlib.sha256(data).hexdigest()!=expected[name]:raise ValueError('TR2 maths table verification failed: '+name)
    return result
