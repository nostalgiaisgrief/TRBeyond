"""Binary CUE sheets with caller-supplied track counts and data modes."""
import re


def parse_cue_tracks(cue, track_count, data_modes):
    """Shared CUE reader; callers supply their game's disc layout policy."""
    tracks, binary, current = [], None, None
    for line in cue.read_text(encoding='utf-8-sig').splitlines():
        line = line.strip()
        if not line or line.upper().startswith('REM '):
            continue
        match = re.fullmatch(r'FILE\s+"(.+)"\s+BINARY', line, re.I)
        if match:
            binary = (cue.parent / match[1]).resolve()
            if not binary.is_file():
                raise ValueError(f'Missing CUE companion: {match[1]}')
            current = None
        elif line.upper().startswith('FILE '):
            raise ValueError('Only BINARY CUE tracks are supported.')
        elif match := re.fullmatch(r'TRACK\s+(\d+)\s+(\S+)', line, re.I):
            if binary is None:
                raise ValueError('CUE track has no FILE.')
            current = dict(number=int(match[1]), kind=match[2].upper(), file=binary, indexes={})
            tracks.append(current)
        elif match := re.fullmatch(r'INDEX\s+(\d+)\s+(\d+):(\d+):(\d+)', line, re.I):
            if current is None or int(match[3]) >= 60 or int(match[4]) >= 75:
                raise ValueError('Invalid CUE index.')
            current['indexes'][int(match[1])] = (int(match[2])*60+int(match[3]))*75+int(match[4])
        elif line.upper().startswith(('PREGAP ', 'POSTGAP ', 'FLAGS ', 'TITLE ', 'PERFORMER ', 'CATALOG ')):
            continue
        else:
            raise ValueError(f'Unsupported CUE directive: {line}')
    if [t['number'] for t in tracks] != list(range(1, track_count + 1)):
        raise ValueError('Unexpected Tomb Raider disc track layout.')
    if tracks[0]['kind'] not in data_modes:
        raise ValueError('The disc data-track type does not match the selected source.')
    for i, track in enumerate(tracks):
        if 1 not in track['indexes'] or (i and track['kind'] != 'AUDIO'):
            raise ValueError('Missing track index or invalid audio track.')
        width = 2048 if track['kind'] == 'MODE1/2048' else 2352
        begin = track['indexes'][1] * width
        end = track['file'].stat().st_size
        if i + 1 < len(tracks) and tracks[i+1]['file'] == track['file']:
            nxt = tracks[i+1]['indexes']
            end = nxt.get(0, nxt.get(1, -1)) * width
        if not 0 <= begin < end <= track['file'].stat().st_size or (end-begin) % width:
            raise ValueError('Invalid or truncated CUE track extent.')
        track.update(begin=begin, end=end, width=width)
    return tracks
