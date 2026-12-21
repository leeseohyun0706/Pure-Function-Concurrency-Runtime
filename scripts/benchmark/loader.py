import json
from pathlib import Path

import pandas as pd


TIME_SCALE = {
    "ns": 1,
    "us": 1_000,
    "ms": 1_000_000,
    "s": 1_000_000_000,
}


def load_results(path: Path) -> pd.DataFrame:
    with path.open() as file:
        payload = json.load(file)

    df = pd.DataFrame(payload["benchmarks"])

    if "error_occurred" in df:
        df = df[~df["error_occurred"].fillna(False)]

    # Exclude mean, median, stddev and CV aggregate rows
    # if "run_type" in df:
    #     df = df[df["run_type"] == "iteration"]

    df = df.copy()

    if df.empty:
        raise ValueError("No raw benchmark measurements")

    df["real_time_ns"] = (
        df["real_time"] * df["time_unit"].map(TIME_SCALE)
    )

    df["cpu_time_ns"] = (
        df["cpu_time"] * df["time_unit"].map(TIME_SCALE)
    )

    df["source"] = str(path)

    return df