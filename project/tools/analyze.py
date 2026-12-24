"""Compares two processing methods on data/<class>_NN.csv  (pip install numpy)

  std  : standard deviation per axis, time domain   (ALGO_STD in config.h)
  hann : linear detrend + Hann window + FFT peak    (ALGO_HANN in config.h)

Also prints the refs and weights to paste into template_matcher.c.
"""
import pathlib
import numpy as np

# MUST match processor.h
FS = 120                      # FFT_SAMPLE_RATE
N = 480                       # FFT_WINDOW_SAMPLES
NFFT = 512                    # WINDOW_SIZE
MIN_AMPLITUDE = 0.05          # g

TRIM = 3 * FS                 # drop start and end of each recording
C_ORDER = ["jack", "squat", "punch", "still"]   # order of names[] in template_matcher.c

# Constants of the hann method, computed like processor_init does.
RAMP = np.arange(N) - (N - 1) / 2.0
HANN = 0.5 * (1.0 - np.cos(2.0 * np.pi * np.arange(N) / N))
HANN_SUM = HANN.sum()         # about N/2
STT = N * (N * N - 1) / 12.0  # sum of (t - t_mean)^2


def fft_peak(signal):
    """prepare_vector_for_fft + compute_fft of processor.c: (frequency, amplitude)."""
    y_mean = signal.mean()
    slope = np.sum(RAMP * (signal - y_mean)) / STT
    x = (signal - (y_mean + slope * RAMP)) * HANN
    mag = np.abs(np.fft.rfft(x, NFFT))[:NFFT // 2]    # rfft zero-pads to NFFT
    mag[0] = 0.0
    idx = int(np.argmax(mag))
    amp = 2.0 * mag[idx] / HANN_SUM
    freq = idx * FS / NFFT if amp >= MIN_AMPLITUDE else 0.0
    return freq, amp


def features_hann(window):
    res = [fft_peak(window[:, axis]) for axis in range(3)]
    return [f for f, _ in res] + [a for _, a in res]


def features_std(window):
    return list(window.std(axis=0))


# method -> (feature function, feature names)
METHODS = {
    "std": (features_std, ["sx", "sy", "sz"]),
    "hann": (features_hann, ["fx", "fy", "fz", "ax", "ay", "az"]),
}


def classify(X, y, rec, classes):
    """Nearest reference, tested each time on a recording not used for training.
    Features are divided by their standard deviation, like weights[] in the firmware."""
    conf = np.zeros((len(classes), len(classes)), int)
    for r in sorted(set(rec.tolist())):
        train = rec != r
        names = [c for c in classes if np.any(train & (y == c))]
        weights = 1.0 / (X[train].std(axis=0) + 1e-6)
        refs = np.array([X[train & (y == c)].mean(axis=0) for c in names])
        for i in np.where(rec == r)[0]:
            err = np.sum(((X[i] - refs) * weights) ** 2, axis=1)
            conf[classes.index(y[i]), classes.index(names[np.argmin(err)])] += 1
    return conf


def print_c_tables(X, y):
    """Refs and weights from all the windows, in the format of template_matcher.c."""
    def row(values):
        return "{ " + ", ".join(f"{v:.3f}f" for v in values) + " }"
    print("\nweights:", row(1.0 / X.std(axis=0)))
    for c in C_ORDER:
        if np.any(y == c):
            print(f"  {row(X[y == c].mean(axis=0))},   /* {c} */")


def main():
    X = {m: [] for m in METHODS}
    y, rec = [], []
    folder = pathlib.Path(__file__).resolve().parent / "data"
    for path in sorted(folder.glob("*.csv")):
        data = np.loadtxt(path, delimiter=",", skiprows=1)[TRIM:-TRIM]
        for s in range(0, len(data) - N + 1, N):          # no overlap: count = 0
            for m, (func, _) in METHODS.items():
                X[m].append(func(data[s:s + N]))
            y.append(path.stem.rsplit("_", 1)[0])
            rec.append(path.stem)
    if not y:
        raise SystemExit("No windows: check the data/ folder and recording length")
    y, rec = np.array(y), np.array(rec)
    classes = sorted(set(y.tolist()))

    for m, (_, feature_names) in METHODS.items():
        Xm = np.array(X[m])
        print(f"\n=== method: {m} ===")
        print("Mean features per class")
        print(f"{'class':10s}" + "".join(f"{n:>8s}" for n in feature_names) + "  windows")
        for c in classes:
            print(f"{c:10s}" + "".join(f"{v:8.2f}" for v in Xm[y == c].mean(axis=0))
                  + f"{np.sum(y == c):9d}")

        conf = classify(Xm, y, rec, classes)
        print(f"\nAccuracy: {100 * np.trace(conf) / conf.sum():.1f}%")
        print("classes:", classes)
        print(conf)                                       # rows = true, columns = predicted
        print_c_tables(Xm, y)


if __name__ == "__main__":
    main()
