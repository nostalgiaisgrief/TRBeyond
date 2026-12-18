"""Preserve raw sectors, including interleaved XA audio outside ISO payloads."""


def extract_media(stream, track, entry, destination, checkpoint=None):
    start = track['begin'] + entry['sector'] * 2352
    remaining = ((entry['size'] + 2047) // 2048) * 2352
    if start < track['begin'] or entry['size'] < 0 or start + remaining > track['end']:
        raise ValueError('Media exceeds data track')
    stream.seek(start)
    with destination.open('wb') as output:
        while remaining:
            if checkpoint:
                checkpoint()
            block = stream.read(min(remaining, 2352 * 256))
            if not block:
                raise ValueError('Truncated PS1 media')
            output.write(block)
            remaining -= len(block)
