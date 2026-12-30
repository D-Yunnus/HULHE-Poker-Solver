import numpy as np
import matplotlib.pyplot as plt
from pathlib import Path

NUM_FLOP_BOARDS = 1286792
NUM_TURN_BOARDS = 13960050
NUM_RIVER_BOARDS = 123156254

HISTOGRAM_LAYOUT = {
    "flop": (NUM_FLOP_BOARDS, 20),
    "turn": (NUM_TURN_BOARDS, 20),
    "river": (NUM_RIVER_BOARDS, 3),
}

def get_histogram_path(
        street: str):

    return Path(__file__).resolve().parent / "bin" / "histograms" / f"{street}_histograms.bin"


def load_histograms_numpy(
        street: str):

    filePath = get_histogram_path(street)
    num_histograms, num_bins = HISTOGRAM_LAYOUT[street]
    expected_size = num_histograms * num_bins * np.dtype("<f4").itemsize

    return np.memmap(filePath,
                     dtype = "<f4",
                     mode = "r",
                     shape = (num_histograms, num_bins))


def plot_histogram(
        index: int,
        street: str):

    histograms = load_histograms_numpy(street)
    histogram = np.asarray(histograms[index], dtype=np.float32)

    numbins = len(histogram)
    binwidth = 1 / numbins
    bincenters = np.arange(numbins) * binwidth + binwidth / 2

    # plot histogram
    [fig, ax] = plt.subplots(figsize = (10, 5))
    ax.bar(bincenters, histogram, width = binwidth)
    ax.set(
        title = f"Equity histogram ({street} index: {index})",
        xlabel = "Equity",
        ylabel = "Probability",
        xlim = (0,1),
        xticks = np.linspace(0, 1, 21),
        ylim = (0,1),
        yticks = np.linspace(0, 1, 3)
    )
    fig.tight_layout()
    plt.show()