"""Same processing as processor.c, applied to data/<class>_NN.csv  (pip install numpy)"""
import pathlib
import numpy as np

# MUST match processor.h
FS = 133                      # FFT_SAMPLE_RATE
N = 480                       # FFT_WINDOW_SAMPLES
NFFT = 512                    # WINDOW_SIZE
MIN_AMPLITUDE = 0.05          # g

TRIM = 3 * FS                 # drop start and end of each recording
NAMES = ["fx", "fy", "fz", "ax", "ay", "az"]


def compute_fft(signal):
    """prepare_vector_for_fft + compute_fft: returns (frequency, amplitude)."""
    x = (signal - signal.mean()).astype(np.float32)
    mag = np.abs(np.fft.rfft(x, NFFT))[:NFFT // 2]    # rfft zero-pads to NFFT
    mag[0] = 0.0
    idx = int(np.argmax(mag))
    amp = 2.0 * mag[idx] / N
    freq = idx * FS / NFFT if amp >= MIN_AMPLITUDE else 0.0
    return freq, amp


def features(window):
    res = [compute_fft(window[:, axis]) for axis in range(3)]
    return [f for f, _ in res] + [a for _, a in res]


X, y, rec = [], [], []
for path in sorted(pathlib.Path("data").glob("*.csv")):
    data = np.loadtxt(path, delimiter=",", skiprows=1)[TRIM:-TRIM]
    for s in range(0, len(data) - N + 1, N):          # no overlap: count = 0
        X.append(features(data[s:s + N]))
        y.append(path.stem.rsplit("_", 1)[0])
        rec.append(path.stem)
if not X:
    raise SystemExit("No windows: check the data/ folder and recording length")
X, y, rec = np.array(X), np.array(y), np.array(rec)
classes = sorted(set(y.tolist()))

print("Mean features per class")
print(f"{'class':10s}" + "".join(f"{n:>8s}" for n in NAMES) + "  windows")
for c in classes:
    print(f"{c:10s}" + "".join(f"{v:8.2f}" for v in X[y == c].mean(axis=0))
          + f"{np.sum(y == c):9d}")

# Nearest reference, tested each time on a recording not used for training.
# Features are standardized because Hz and g have different scales.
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

print(f"\nAccuracy: {100 * np.trace(conf) / conf.sum():.1f}%")
print("classes:", classes)
print(conf)                                           # rows = true, columns = predicted
