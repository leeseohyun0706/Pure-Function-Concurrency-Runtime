import pandas as pd

def runtime_metrics(df : pd.DataFrame):
    df = df.copy()

    df["time_per_task_ns"] = (
        df["real_time_ns"] / df["tasks_count"]
    )

    df["throughput_m"] = (
        df["items_per_second"] / 1_000_000
    )

    df["steals_per_task"] = (
        df["steal_attempts"] /
        df["tasks_completed"].replace(0, float("nan"))
    )

    df["stolen_task_pct"] = (
        df["stolen_tasks"] /
        df["tasks_completed"].replace(0, float("nan"))
        * 100
    )

    df["steal_success_pct"] = df["steal_success_pct"].where(
        df["steal_attempts"] > 0
    )
    
    group = df.groupby([
        "experiment",
        "series",
        "workload",
        "tasks_count",
        "complexity",
        "workers",
        "spins"
    ])["throughput_m"]

    df["cv_pct"] = (
        group.transform("std")
        / group.transform("mean").replace(0, float("nan"))
        * 100
    )

    return df