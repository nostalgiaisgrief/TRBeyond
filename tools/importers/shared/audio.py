"""16-bit PCM output and stereo resampling for the Beyond importers."""
import hashlib
import io
import wave


class SampleBank:
    """Assign indices in first-use order, deduplicating complete WAV records."""
    def __init__(self):
        self.data = bytearray()
        self._indices = {}

    def add(self, wav):
        key = hashlib.sha256(wav).digest()
        if key not in self._indices:
            self._indices[key] = len(self._indices)
            self.data.extend(wav)
        return self._indices[key]


def wav_bytes(samples, channels, rate):
    output = io.BytesIO()
    with wave.open(output, 'wb') as wav:
        wav.setparams((channels, 2, rate, 0, 'NONE', 'not compressed'))
        wav.writeframes(samples)
    return output.getvalue()


def extract_cd_audio(track, destination, checkpoint=None):
    """Copy the exact PCM extent from the CUE, excluding adjacent pregaps."""
    remaining = track['end'] - track['begin']
    if track['begin'] < 0 or remaining <= 0 or remaining % 4:
        raise ValueError('Invalid stereo PCM extent')
    with track['file'].open('rb') as source, wave.open(str(destination), 'wb') as output:
        output.setparams((2, 2, 44100, 0, 'NONE', 'not compressed'))
        source.seek(track['begin'])
        while remaining:
            if checkpoint:
                checkpoint()
            chunk = source.read(min(remaining, 1024 * 1024))
            if not chunk:
                raise ValueError('Truncated audio track.')
            output.writeframesraw(chunk)
            remaining -= len(chunk)


class StereoResampler:
    """Emit packed stereo samples without FFmpeg plane padding."""
    def __init__(self):
        import av
        self.resampler = av.AudioResampler(format='s16', layout='stereo', rate=44100)

    def blocks(self, frame):
        # Passing None drains any samples buffered at the end of the stream.
        for pcm in self.resampler.resample(frame):
            yield bytes(pcm.planes[0])[:pcm.samples * 4]


def decode_audio(source, destination, checkpoint=None):
    import av
    with av.open(str(source)) as container, wave.open(str(destination), 'wb') as output:
        output.setparams((2, 2, 44100, 0, 'NONE', 'not compressed'))
        resampler = StereoResampler()
        for frame in container.decode(audio=0):
            if checkpoint:
                checkpoint()
            for chunk in resampler.blocks(frame):
                output.writeframesraw(chunk)
        for chunk in resampler.blocks(None):
            output.writeframesraw(chunk)
        if not output.getnframes():
            raise ValueError(f'No audio samples in {source.name}.')
