"""PC data locations verified separately in the retail and Times executables."""
from dataclasses import dataclass
from .title import AUTHORITY


@dataclass(frozen=True)
class Edition:
    sha256: str
    trig: int
    atan: int
    audio: int
    seed: int
    sparse_audio: bool = False
    include_placed: bool = False


RETAIL = Edition(AUTHORITY, 0x4b56a4, 0x4b4680, 0x4b06c0, 0x4b96a4)
TIMES = Edition('cebf39d69dbb6c1dff565c510cd50194fd59d77f2d023de606b04a51cd772958',
                0x4b56f8, 0x4b46d4, 0x4b0754, 0x4b96f8, sparse_audio=True, include_placed=True)
