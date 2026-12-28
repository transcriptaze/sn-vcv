#!python3

import argparse

import numpy as np
import scipy.signal as signal
import matplotlib.pyplot as plt

HAMMING = "hamming"
KAISER = ("kaiser", 8.6)
BLACKMAN = "blackman"


def FIR4(fs, fc, N, window, draw=False):
    oversampling = 4
    f0 = fc / (fs * oversampling / 2.0)
    taps = signal.firwin(N, f0, window=window)
    w, h = signal.freqz(taps, fs=fs * oversampling)

    polyphase = taps.reshape(-1, 4).T

    print()
    print("constexpr struct {")
    print(f"    const double taps[{len(polyphase)}][{len(polyphase[0])}];")
    print(f"}} POLYPHASE_{int(fs)/1000}kHz_{int(fc/1000)}kHz_{oversampling}x{{")
    print("    // clang-format off")
    print("    .taps = {")

    for phase in polyphase:
        print("        {")
        for ix in range(0, len(phase), 4):
            values = ", ".join(f"{x: .8e}" for x in phase[ix : ix + 4])
            print(f"            {values},")
        print("        },")

    print("    },")
    print("    // clang-format on")
    print("};")
    print()

    if draw:
        plot(w, h, f0, fs)


def plot(w, h, f0, fs):
    plt.figure(figsize=(12, 6))
    plt.semilogx(w, 20 * np.log10(abs(h)))
    plt.title("polyphase filter")
    plt.xlabel("Frequency [Hz]")
    plt.ylabel("Amplitude [dB]")
    plt.margins(0, 0.1)
    plt.grid(which="both", axis="both")
    plt.axvline(f0, color="green")  # cutoff frequency
    plt.axvline(fs / 2, color="red")  # Nyquist frequency
    plt.axhline(-3, color="red")  # -3dB
    plt.show()


def parse():
    parser = argparse.ArgumentParser(description="4x oversampling polyphase FIR LPF")

    parser.add_argument("--fs", type=float, required=True, help="Sampling rate (Hz)")
    parser.add_argument("--fc", type=float, required=True, help="Cutoff frequency (Hz)")
    parser.add_argument("--taps", type=int, required=True, help="Number of filter taps")
    parser.add_argument(
        "--window",
        type=str,
        default="blackman",
        help="Window function (hamming, blackman or kaiser)",
    )
    parser.add_argument("--plot", action="store_true", help="Plot the filter response")

    return parser.parse_args()


def main():
    args = parse()
    fs = args.fs
    fc = args.fc
    N = args.taps

    window = BLACKMAN
    if args.window == "kaiser":
        window = KAISER
    elif args.window == "hamming":
        window = HAMMING

    print("Polyphase FIR")
    print(">>>  oversampling: 4x")
    print(f">>>           fs: {fs / 1000}kHz")
    print(f">>>           fc: {fc / 1000}kHz")
    print(f">>>         taps: {args.taps}")
    print(f">>>       window: {window}")

    FIR4(fs, fc, N, window, args.plot)


if __name__ == "__main__":
    main()
