import numpy as np
import matplotlib.pyplot as plt
from pathlib import Path

from concurrent.futures import ThreadPoolExecutor
import kmedoids
import time

from plot_equity_histograms import load_histograms_numpy
from plot_equity_histograms import HISTOGRAM_LAYOUT

def histogram_chunk(
        street: str,
        chunksize: int):

    histograms = load_histograms_numpy(street)
    for chunkStart in range(0, histograms.shape[0], chunksize):
        yield np.asarray(histograms[chunkStart:chunkStart + chunksize], dtype=np.float32)


# obtain histogram sample
def histogram_sampling(
        street : str,
        samplesize : int,
        chunksize : int,
        seed : int,
        validationIndexes : np.array | None = None):

    numBins = load_histograms_numpy(street).shape[1]
    
    randGen = np.random.default_rng(seed)

    sampleHistograms = np.empty((0, numBins), dtype = np.float32) # sample of histograms initialised
    sampleIndexes = np.empty(0, dtype = np.int64) # card index associated with each sampled histogram
    sampleRandKeys = np.empty(0, dtype = np.float64) # random number assigned to each histogram
    
    chunkIndexOffset = 0

    validationIndexSet = set()
    if validationIndexes is not None:
        validationIndexSet = set(np.asarray(validationIndexes, dtype=np.int64).tolist())

    for histogramsChunk in histogram_chunk(street, chunksize):

        # enumerator over chunk
        indexes = chunkIndexOffset + np.arange(len(histogramsChunk), dtype = np.int64)
        chunkIndexOffset += len(histogramsChunk)

        isValidation = np.fromiter(
            (int(index) not in validationIndexSet for index in indexes),
            dtype = np.bool_,
            count = len(indexes))
        histogramTrain = histogramsChunk[isValidation]
        indexesTrain = indexes[isValidation]

        if len(histogramTrain) == 0:
            continue

        # available for choosing = sample so far + current training chunk
        randKeys = randGen.random(len(histogramTrain))
        availableKeys = np.concatenate((sampleRandKeys, randKeys))
        availableHistograms = np.concatenate((sampleHistograms, histogramTrain), axis=0)
        availableIndexes = np.concatenate((sampleIndexes, indexesTrain))

        # subsample from the previous chunk subsample + new chunk
        count = min(samplesize, len(availableKeys)) # size of subsample
        sampleFromAvailable = np.argpartition(availableKeys, -count)[-count:] # the subsample chooses the highest rand keys

        # new subsample values
        sampleRandKeys = availableKeys[sampleFromAvailable]
        sampleHistograms = availableHistograms[sampleFromAvailable]
        sampleIndexes = availableIndexes[sampleFromAvailable]

    return sampleHistograms, sampleIndexes



def compute_emd_matrix(
        histograms: np.ndarray,
        blockSize: int,
        numthreads: int | None = None):
    
    numrows, numbins = histograms.shape
    distanceMatrix = np.empty((numrows, numrows), dtype = np.float32) # initialise distance matrix

    # ensure that on conversion to np.float32 values are normalised (if not already that dtype)
    values = np.asarray(histograms, dtype = np.float32)
    normalisation = values.sum(axis = 1, keepdims = True)
    cdfs = np.cumsum(values / normalisation, axis = 1)

    # compute pairwise distances block-by-block
    blocks = range(0, numrows, blockSize)
    blockDistanceMatrixIndices = (
        (
            i_start,
            min(i_start + blockSize, numrows),
            j_start,
            min(j_start + blockSize, numrows)
        )
        for i_start in blocks
        for j_start in range(i_start, numrows, blockSize) # only consider upper triangle to avoid repeated computation
    )

    binwidth = 1 / numbins
    def compute_block_distance_matrix(
            bounds: tuple[int, int, int, int]):
        i_start, i_end, j_start, j_end = bounds
        # calculate emd
        emd = np.abs(cdfs[i_start:i_end, None, :] - cdfs[None, j_start:j_end, :]).sum(axis = 2) * binwidth

        distanceMatrix[i_start:i_end, j_start:j_end] = emd
        # fills lower diagonal
        if i_start != j_start:
            distanceMatrix[j_start:j_end, i_start:i_end] = emd.T

    # parallelisation of blocks
    with ThreadPoolExecutor(max_workers = numthreads) as executor:
        for _ in executor.map(compute_block_distance_matrix, blockDistanceMatrixIndices):
            pass

    # diagonals of distance matrices is 0
    np.fill_diagonal(distanceMatrix, 0.0)

    return distanceMatrix


def assign_clusters(
        street: str,
        medoids: np.ndarray,
        chunksize: int,
        outputDir: Path,
        cfdBatches: int = 4_096,
        medoidBatches: int = 32):
    
    # cfds for each medoid
    normalisations = medoids.sum(axis = 1, keepdims = True)
    medoidscdfs = np.cumsum(medoids / normalisations, axis = 1)

    chunkIndexOffset = 0
    temporaryOutput = outputDir.with_name(f"{outputDir.name}.tmp")
    outputDir.parent.mkdir(parents=True, exist_ok=True)
    with temporaryOutput.open("wb") as outputFile:
        for histogramsChunk in histogram_chunk(street, chunksize):

            # find cfd of histogram
            histograms = np.asanyarray(histogramsChunk, dtype = np.float32)
            normalisations = histograms.sum(axis = 1, keepdims = True)
            cdfs = np.cumsum(histograms / normalisations, axis = 1)

            # use emd to find the closest medoid
            closestmedoids = np.empty(len(cdfs), dtype = np.int32)
            for start in range(0, len(cdfs), cfdBatches):
                end = min(start + cfdBatches, len(cdfs))
                cfdBatch = cdfs[start:end]
                bestDistances = np.full(len(cfdBatch), np.inf, dtype = np.float32)
                bestMedoids = np.zeros(len(cfdBatch), dtype = np.int32)

                # for each cfd in a batch iterate over each medoid and find the medoid that minimises emd
                for medoidStart in range(0, len(medoids), medoidBatches):
                    medoidEnd = min(medoidStart + medoidBatches, len(medoids))

                    # calculate emd for a given medoid
                    distances = np.abs(cfdBatch[:, None, :] - medoidscdfs[None, medoidStart:medoidEnd, :]).sum(axis = 2)
                    localMedoids = np.argmin(distances, axis = 1)
                    localDistances = distances[np.arange(len(cfdBatch)), localMedoids]

                    # check if it is a smaller distance than the current smallest distance
                    is_better = localDistances < bestDistances
                    bestDistances[is_better] = localDistances[is_better]
                    bestMedoids[is_better] = medoidStart + localMedoids[is_better]

                closestmedoids[start:end] = bestMedoids # closest medoid for a given batch

            # C++ reads raw little-endian int32 values, one for each board index.
            outputFile.write(closestmedoids.astype("<i4", copy = False).tobytes())
            chunkIndexOffset += len(histogramsChunk)

    temporaryOutput.replace(outputDir)


def compute_emd(
        histogram: np.ndarray,
        medoidHistograms: np.ndarray):

    histogram = np.asarray(histogram, dtype=np.float32)
    medoidHistograms = np.asarray(medoidHistograms, dtype=np.float32)

    histogramCDF = np.cumsum(histogram / histogram.sum(), dtype=np.float32)
    medoidCDFS = np.cumsum(
        medoidHistograms / medoidHistograms.sum(axis=1, keepdims=True),
        axis=1,
        dtype=np.float32,
    )
    distances = np.sum(np.abs(medoidCDFS - histogramCDF), axis=1) * (1.0 / histogram.shape[0])

    return np.argmin(distances), np.min(distances)


def cluster_model(
        street: str,
        numcluster: int = 5000, # 500 default bucket for each street
        samplesize: int = 100_000,
        sampleBatchsize : int = 25_000,
        histogramsChunksize: int = 100_000,
        threadChunksize: int = 512,
        seed: int = 42,
        threadnum: int = 4):

    # timer
    start = time.perf_counter()

    # intialise bootstrap
    medoidsSample = np.empty((0, load_histograms_numpy(street).shape[1]), dtype = np.float32)

    # subsampling training
    numSampleBatches = (samplesize + sampleBatchsize - 1) // sampleBatchsize
    for i in range(0, numSampleBatches):

        histogramTrain, indexesTrain = histogram_sampling(
            street, sampleBatchsize, histogramsChunksize, seed + i)
        distanceMatrix = compute_emd_matrix(histogramTrain, threadChunksize, threadnum)

        model = kmedoids.KMedoids(
            n_clusters = numcluster,
            metric = "precomputed", # computed via emd
            method = "fasterpam",
            random_state = seed)
        model.fit_predict(distanceMatrix)
        medoidsSampleIndexes = model.medoid_indices_
        medoidsHistograms = histogramTrain[medoidsSampleIndexes]

        medoidsSample = np.concatenate((medoidsSample, medoidsHistograms), axis = 0)
        
    # bagged
    distanceMatrix = compute_emd_matrix(medoidsSample, threadChunksize, threadnum)
    model = kmedoids.KMedoids(
        n_clusters = numcluster,
        metric = "precomputed",
        method = "fasterpam",
        random_state = seed)
    model.fit_predict(distanceMatrix)
    medoidsSampleIndexes = model.medoid_indices_
    medoidsHistograms = medoidsSample[medoidsSampleIndexes]

    # total distance from medoids sum
    total = 0
    for histogramChunk in histogram_chunk(street, histogramsChunksize):
        for histogram in histogramChunk:
            _, minEMD = compute_emd(histogram, medoidsHistograms)
            total += minEMD

    end = time.perf_counter()
    print(f"Elapsed: {end - start:.1f} s")
    print(f"Average EMD: {total / HISTOGRAM_LAYOUT[street][0]}")

    return medoidsHistograms, total


def best_cluster_model(
        street: str,
        seeds: np.ndarray):

    bestMedoids = np.empty((0, load_histograms_numpy(street).shape[1]), dtype=np.float32)
    bestTotal = np.inf
    for seed in seeds:
        medoids, total = cluster_model(street=street, seed=int(seed))

        if total < bestTotal:
            bestTotal = total
            bestMedoids = medoids

    return bestMedoids


def construct_buckets(
        street: str,
        seeds : np.array,
        chunksize: int):

    outputDir = Path(__file__).resolve().parent / "abstractions"

    medoids = best_cluster_model(street, seeds)

    assign_clusters(
        street,
        medoids,
        chunksize,
        outputDir / f"{street}_buckets.bin")



def main():
    construct_buckets("flop", np.asarray([42]), chunksize = 100_000)

if __name__ == "__main__":
    main()