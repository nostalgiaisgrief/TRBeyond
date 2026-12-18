"""Level names, disc layouts and sine table shared by TR1 editions."""
import math
import struct

from importers.shared.cue import parse_cue_tracks

LEVELS = ['GYM', 'TITLE', 'CUT1', 'CUT2', 'CUT3', 'CUT4', 'LEVEL1', 'LEVEL2',
          'LEVEL3A', 'LEVEL3B', 'LEVEL4', 'LEVEL5', 'LEVEL6', 'LEVEL7A', 'LEVEL7B',
          'LEVEL8A', 'LEVEL8B', 'LEVEL8C', 'LEVEL10A', 'LEVEL10B', 'LEVEL10C']


def cue_tracks(cue, ps1=False):
    return parse_cue_tracks(cue, 57 if ps1 else 10,
                            ('MODE2/2352',) if ps1 else ('MODE1/2352', 'MODE1/2048'))


def generated_sine():
    return struct.pack('<1025h', *(round(16384*math.sin(i*math.pi/2048)) for i in range(1025)))
