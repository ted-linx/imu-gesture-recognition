"""Compares the std and hann methods on data/*.csv"""
import pathlib
import numpy as np

# must match processor.h
FS = 120
N = 480
NFFT = 512
MIN_AMPLITUDE = 0.05

TRIM = 3 * FS
C_ORDER = ["jack", "squat", "punch", "still"]

RAMP = np.arange(N) - (N - 1) / 2.0
HANN = 0.5 * (1.0 - np.cos(2.0 * np.pi * np.arange(N) / N))
HANN_SUM = HANN.sum()
STT = N * (N * N - 1) / 12.0


def fft_peak(signal):
    y_mean = signal.mean()
    slope = np.sum(RAMP * (signal - y_mean)) / STT
    x = (signal - (y_mean + slope * RAMP)) * HANN
    mag = np.abs(np.fft.rfft(x, NFFT))[:NFFT // 2]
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


METHODS = {
    "std": (features_std, ["sx", "sy", "sz"]),
    "hann": (features_hann, ["fx", "fy", "fz", "ax", "ay", "az"]),
}


def classify(X, y, rec, classes):
    # leave one recording out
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
    def row(values):
        return "{ " + ", ".join(f"{v:.3f}f" for v in values) + " }"
    print("\nweights:", row(1.0 / X.std(axis=0)))
    for c in C_ORDER:
        if np.any(y == c):
            print(f"  {row(X[y == c].mean(axis=0))}, // {c}")


def main():
    X = {m: [] for m in METHODS}
    y, rec = [], []
    folder = pathlib.Path(__file__).resolve().parent / "data"
    for path in sorted(folder.glob("*.csv")):
        data = np.loadtxt(path, delimiter=",", skiprows=1)[TRIM:-TRIM]
        for s in range(0, len(data) - N + 1, N):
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
        print(conf)  # rows = true, columns = predicted
        print_c_tables(Xm, y)


if __name__ == "__main__":
    main()
