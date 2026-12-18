"""PS1 MDEC and PC RPL to the lossless TRBMOV1 runtime cache."""
from fractions import Fraction
import struct

from .audio import StereoResampler
from .manifest import Cancelled


def ps1_frame_rate(source):
    """Read MDEC frame cadence from raw XA sectors (150 sectors/second).

    FFmpeg reports 15 fps even for TR2's 30 fps ANCIENT and LOGO streams.
    Do not infer timing from filenames or change ordinary RPL handling.
    """
    frames = []
    with source.open('rb') as stream:
        for sector in range(3000):
            raw = stream.read(2352)
            if len(raw) != 2352:
                break
            if raw[24:28] == b'\x60\x01\x01\x80' and struct.unpack_from('<H', raw, 28)[0] == 0:
                frames.append((sector, struct.unpack_from('<I', raw, 32)[0]))
    if len(frames) < 2:
        return None
    rate = Fraction(150 * (frames[-1][1] - frames[0][1]), frames[-1][0] - frames[0][0])
    for candidate in (15, 30):
        if abs(float(rate) - candidate) < 0.1:
            return Fraction(candidate)
    raise ValueError('Unsupported PS1 movie sector cadence')


def convert(source, destination, cancel=None):
    import av
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = destination.with_suffix('.tmp')
    try:
        with av.open(str(source)) as container, temporary.open('wb') as output:
            video = container.streams.video[0]
            rate = ps1_frame_rate(source) if source.suffix.upper() == '.FMV' else None
            rate = rate or video.average_rate
            # Escape 130 RPL reports 0/0 in FFmpeg. Read the explicit rate
            # from the ninth line of the original ARMovie header.
            if not rate:
                with source.open('rb') as header:
                    lines = [header.readline(1024) for _ in range(9)]
                if lines[0].strip() == b'ARMovie':
                    rate = Fraction(lines[8].split()[0].decode('ascii'))
            width, height = (video.codec_context.width, video.codec_context.height)
            if not rate or not 0 < width <= 2048 or (not 0 < height <= 2048):
                raise ValueError('Invalid video dimensions/rate')
            output.write(bytes(40))
            count = 0
            audio = bytearray()
            resampler = StereoResampler()
            for packet in container.demux():
                if cancel is not None and cancel.is_set():
                    raise Cancelled('Movie conversion cancelled')
                for frame in packet.decode():
                    if isinstance(frame, av.VideoFrame):
                        rgb = frame.reformat(format='rgb24')
                        plane = rgb.planes[0]
                        data = memoryview(plane)
                        for row in range(height):
                            output.write(data[row * plane.line_size:row * plane.line_size + width * 3])
                        count += 1
                    elif isinstance(frame, av.AudioFrame):
                        for block in resampler.blocks(frame):
                            audio.extend(block)
            for block in resampler.blocks(None):
                audio.extend(block)
            if not count:
                raise ValueError('No video frames')
            output.write(audio)
            output.seek(0)
            output.write(struct.pack('<8s8I', b'TRBMOV1\x00', width, height, rate.numerator, rate.denominator, count, 44100, 2, len(audio)))
        temporary.replace(destination)
        print(f'{source.name}: {count} frames, {width}x{height}, {rate} fps, {len(audio) // 4} audio samples')
    finally:
        if temporary.exists():
            temporary.unlink()
