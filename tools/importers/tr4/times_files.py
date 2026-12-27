"""Setup-owned Times files. Saves and the original programs are never assets."""
TRACKS = {
    0: '044_ATTACK_PART_I.WAV', 2: '100_ATTACK_PART_II.WAV', 5: '073_SECRET.WAV',
    7: '042_ACTION_PART_IV.WAV', 55: '045_AUTHENTIC_TR.WAV', 56: '060_GODS_PART_III.WAV',
    58: '059_GODS_PART_II.WAV', 75: '051_EGYPTIAN_MOOD_PART_I.WAV',
    98: '062_JEEP_THRILLS_MAX.WAV', 104: '039_TR4_TITLE_Q10.WAV', 107: '101_A1_IN_DARK.WAV',
}
ORIGINALS = ['SCRIPT.DAT', 'ENGLISH.DAT', 'UK.BMP', 'DATA/UKLOGO.PAK', 'DATA/CUTSEQ.PAK',
             'DATA/TITLE.TR4', 'DATA/OFFICE.TR4', 'DATA/TIMES.TR4'] + [
                 'AUDIO/' + name for name in TRACKS.values()]
CACHES = ('angkor.bv4', 'angkor.bv4.animation', 'runtime.bv4', 'sounds.bv4', 'hair.bv4',
          'inventory.bv4', 'items.bv4', 'lara.bv4', 'lighting.bv4', 'sprites.bv4', 'water.bv4')
FILES = ORIGINALS + ['NATIVE/title.bv4', 'NATIVE/title.bv4.animation', 'NATIVE/cutscenes.bv4'] + [
    folder + name for folder in ('NATIVE/', 'NATIVE/levels/2/') for name in CACHES
    if folder + name != 'NATIVE/sounds.bv4']
