import numpy as np
import matplotlib.pyplot as plt

from scipy import signal

FS = 48_000  # 48kHz
FS4 = 4 * FS  # 4x48kHz
FS2 = FS4 / 2  # stage 1 out (96 kHz)
F0 = 16_000  # 16kHz

# FS = 12_000 # 48_000  # 48kHz
# FS4 = 4 * FS  # 4x48kHz
# FS2 = FS4 / 2  # stage 1 out (96 kHz)
# F0 = 4_000 # 16_000  # 16kHz

def halfband(numtaps: int, f_pass: float, fs: float) -> np.ndarray:
    f_stop = 0.5 * fs - f_pass
    if not (0 < f_pass < f_stop < 0.5 * fs):
        raise ValueError("Invalid band edges for half-band filter.")

    taps = signal.remez(
        numtaps,
        bands=[0.0, f_pass, f_stop, 0.5 * fs],
        desired=[1.0, 0.0],
        weight=[1.0, 1.0],
        fs=fs,
    )

    if numtaps % 2 == 1:
        center = (numtaps - 1) // 2
        for idx in range(numtaps):
            if idx != center and (idx - center) % 2 == 0:
                taps[idx] = 0.0
        taps[center] = 0.5

    taps = taps / np.sum(taps)
    return taps


fir1 = halfband(numtaps=19, f_pass=F0, fs=FS4)
fir2 = halfband(numtaps=43, f_pass=F0, fs=FS2)

for name, h, fs in [("stage 1 (192kHz)", fir1, FS4), ("stage 2 (96kHz)", fir2, FS2)]:
    f_stop = 0.5 * fs - F0
    w, resp = signal.freqz(h, worN=8192, fs=fs)
    mag_db = 20 * np.log10(np.maximum(np.abs(resp), 1e-12))
    pb_ripple = np.max(mag_db[w <= F0]) - np.min(mag_db[w <= F0])
    sb_atten = -np.max(mag_db[w >= f_stop])
    print(
        f"{name}: taps={len(h)}, passband ripple:{pb_ripple:.4f} dB, stopband attenuation:{sb_atten:.1f} dB"
    )

# taps
print("stage 1:")
print("========")
print(fir1)

print("stage 2:")
print("========")
print(fir2)

# plot

freqs = np.linspace(0, 0.5 * FS4, 16384)

_, f1 = signal.freqz(fir1, worN=freqs, fs=FS4)
_, f2 = signal.freqz(fir2, worN=freqs, fs=FS2)

mag1_db = 20 * np.log10(np.maximum(np.abs(f1), 1e-12))
mag2_db = 20 * np.log10(np.maximum(np.abs(f2), 1e-12))
casc_db = mag1_db + mag2_db

fig, ax = plt.subplots(figsize=(12, 6))

ax.plot(freqs / 1000, mag1_db, "--", label="stage 1", alpha=0.8)
ax.plot(freqs / 1000, mag2_db, ":", label="stage 2", alpha=0.8)
ax.plot(freqs / 1000, casc_db, "-", label="cascaded", linewidth=1.8)
ax.axhline(-75, color="r", linestyle="-.", linewidth=1, label="-75 dB Target")
ax.axvline(24, color="k", linestyle=":", linewidth=1, label="24 kHz")
ax.set_xlim(0, 96)
ax.set_ylim(-110, 5)
ax.set_ylabel("dB")
ax.set_xlabel("kHz")
ax.set_title("2-stage half-band decimator")
ax.grid(True, which="both", alpha=0.3)
ax.legend(loc="lower left", fontsize=8)

fig.tight_layout()
plt.show()
