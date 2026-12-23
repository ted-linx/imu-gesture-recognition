"""Compares two processing methods on data/<class>_NN.csv  (pip install numpy)

  mean : mean removal + rectangular window (the previous processor.c)
  hann : linear detrend + Hann window (the current processor.c, must match it)
"""
import pathlib
import numpy as np

# MUST match processor.h
FS = 120                      # FFT_SAMPLE_RATE
N = 480                       # FFT_WINDOW_SAMPLES
NFFT = 512                    # WINDOW_SIZE
MIN_AMPLITUDE = 0.05          # g

TRIM = 3 * FS                 # drop start and end of each recording
NAMES = ["fx", "fy", "fz", "ax", "ay", "az"]

# Constants of the hann method, computed like processor_init does.
T_MEAN = (N - 1) / 2.0
RAMP = (np.arange(N) - T_MEAN).astype(np.float32)
HANN = (0.5 * (1.0 - np.cos(2.0 * np.pi * np.arange(N) / N))).astype(np.float32)
HANN_SUM = float(HANN.sum())  # about N/2
STT = N * (N * N - 1) / 12.0  # sum of (t - t_mean)^2


def prepare_mean(signal):
    """prepare_vector_for_fft of the previous version: remove the mean."""
    return (signal - signal.mean()).astype(np.float32)


def prepare_hann(signal):
    """prepare_vector_for_fft of the current version: linear fit removed, then Hann."""
    y = signal.astype(np.float32)
    y_mean = np.float32(y.mean())
    slope = np.float32(np.sum(RAMP * (y - y_mean)) / STT)
    trend = y_mean + slope * RAMP
    return (y - trend) * HANN


# method -> (prepare function, amplitude scale)
METHODS = {
    "mean": (prepare_mean, N),
    "hann": (prepare_hann, HANN_SUM),
}


def compute_fft(signal, method):
    """prepare + compute_fft of processor.c: returns (frequency, amplitude)."""
    prepare, scale = METHODS[method]
    x = prepare(signal)
    mag = np.abs(np.fft.rfft(x, NFFT))[:NFFT // 2].astype(np.float32)  # rfft zero-pads to NFFT
    mag[0] = 0.0
    idx = int(np.argmax(mag))
    amp = 2.0 * float(mag[idx]) / scale
    freq = idx * FS / NFFT if amp >= MIN_AMPLITUDE else 0.0
    return freq, amp


def features(window, method):
    res = [compute_fft(window[:, axis], method) for axis in range(3)]
    return [f for f, _ in res] + [a for _, a in res]


def classify(X, y, rec, classes):
    """Nearest reference, tested each time on a recording not used for training.
    Features are standardized because Hz and g have different scales."""
    conf = np.zeros((len(classes), len(classes)), int)
    for r in sorted(set(rec.tolist())):
        train = rec != r
        if not train.any():
            continue
        mu, sd = X[train].mean(axis=0), X[train].std(axis=0) + 1e-6
        Z = (X - mu) / sd
        names = [c for c in classes if np.any(train & (y == c))]
        refs = np.array([Z[train & (y == c)].mean(axis=0) for c in names])
        for i in np.where(rec == r)[0]:
            guess = names[np.argmin(np.linalg.norm(refs - Z[i], axis=1))]
            conf[classes.index(y[i]), classes.index(guess)] += 1
    return conf


X = {m: [] for m in METHODS}
y, rec = [], []
for path in sorted(pathlib.Path("data").glob("*.csv")):
    data = np.loadtxt(path, delimiter=",", skiprows=1)[TRIM:-TRIM]
    for s in range(0, len(data) - N + 1, N):          # no overlap: count = 0
        for m in METHODS:
            X[m].append(features(data[s:s + N], m))
        y.append(path.stem.rsplit("_", 1)[0])
        rec.append(path.stem)
if not y:
    raise SystemExit("No windows: check the data/ folder and recording length")
y, rec = np.array(y), np.array(rec)
X = {m: np.array(v) for m, v in X.items()}
classes = sorted(set(y.tolist()))

for m in METHODS:
    print(f"\n=== method: {m} ===")
    print("Mean features per class")
    print(f"{'class':10s}" + "".join(f"{n:>8s}" for n in NAMES) + "  windows")
    for c in classes:
        print(f"{c:10s}" + "".join(f"{v:8.2f}" for v in X[m][y == c].mean(axis=0))
              + f"{np.sum(y == c):9d}")

    conf = classify(X[m], y, rec, classes)
    print(f"\nAccuracy: {100 * np.trace(conf) / conf.sum():.1f}%")
    print("classes:", classes)
    print(conf)                                       # rows = true, columns = predicted

# Correctness check: how far the two methods are on the same windows.
diff = np.abs(X["mean"] - X["hann"])
print("\n=== difference mean vs hann (mean absolute, per feature) ===")
print("".join(f"{n:>8s}" for n in NAMES))
print("".join(f"{v:8.3f}" for v in diff.mean(axis=0)))
