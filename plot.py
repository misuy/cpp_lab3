import matplotlib.pyplot as plt
import pandas as pd
import numpy as np

import matplotlib.pyplot as plt
import numpy as np

def load_data(path):
    df = pd.read_csv(path, header=None)
    data = list(df[0])
    for i in range(len(data)):
        data[i] = int(data[i])

    return np.array(data)

def plot_convert(type):
    fig, ax = plt.subplots(figsize=(15, 10))
    for method in ["naive", "avx2", "mt"]:
        S = []
        T = []
        size = 32
        while size < 262144:
            data = load_data(f"bench/{type}/{method}/{size}")
            S.append(size)
            T.append(data.mean())
            size *= 2

        S = np.array(S)
        T = np.array(T)
        approx = np.poly1d(np.polyfit(S, T, 1))
        ax.scatter(S, T, label=method)
        ax.plot(S, approx(S), label=method+" (approx)", linewidth=2)

    plt.xlabel("items")
    plt.ylabel("time, ns")
    plt.grid(True)
    plt.title(f"rgb_yuv_{type}_time(N) naive vs avx2")
    plt.legend()
    plt.savefig(f"charts/{type}_naive_vs_avx2.png")

def plot_convert_log(type):
    fig, ax = plt.subplots(figsize=(15, 10))
    for method in ["naive", "avx2", "mt"]:
        S = []
        T = []
        size = 32
        while size <= 1048576:
            data = load_data(f"bench/{type}/{method}/{size}")
            S.append(size)
            T.append(data.mean())
            size *= 2

        S = np.array(S)
        T = np.array(T)
        approx = np.poly1d(np.polyfit(S, T, 2))
        ax.scatter(S, T, label=method)
        ax.plot(S, approx(S), label=method+" (approx)", linewidth=2)

    plt.xlabel("items (log scale)")
    plt.ylabel("time, ns")
    plt.xscale("log")
    plt.grid(True)
    plt.title(f"rgb_yuv_{type}_time(N) naive vs avx2 (log scale)")
    plt.legend()
    plt.savefig(f"charts/{type}_naive_vs_avx2_log.png")

plot_convert("planar_convert")
plot_convert_log("planar_convert")
