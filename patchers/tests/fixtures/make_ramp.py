"""Write ramp.wav: 1024 Hz, mono, 16 bit, 200 frames; frame k = (k - 100) / 256."""
import struct
import wave
from pathlib import Path

with wave.open(str(Path(__file__).with_name("ramp.wav")), "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(1024)
    w.writeframes(b"".join(struct.pack("<h", (k - 100) * 128) for k in range(200)))
