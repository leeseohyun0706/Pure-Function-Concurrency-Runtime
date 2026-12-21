
EXPERIMENTS = {
    "MPMCInjection": ("injection_queue", "MPMC"),
    "MutexInjection": ("injection_queue", "Mutex"),

    "ParkIdlePolicy": ("idle_strategy", "Park"),
    "YieldIdlePolicy": ("idle_strategy", "Yield"),
    "SpinThenParkIdlePolicy": ("idle_strategy", "SpinThenPark"),

    "BulkStealingPolicy": ("stealing_mode", "Bulk"),
    "SingleStealingPolicy": ("stealing_mode", "Single"),
    "NoStealingPolicy": ("stealing_mode", "Disabled"),
    
    "DefaultAllocatorPolicy": ("allocator", "Default"),
    "PmrSynchronizedPoolAllocatorPolicy" : ("allocator", "PmrSynchronizedPool")
}

def adapt_runtime(df):
    df = df.copy()

    names = df["name"]

    df[["policy", "workload"]] = names.str.extract(
        r"^BM_Runtime<([^,]+),\s*([^>]+)>"
    )

    df = df[df["policy"].notna()].copy()

    unknown = set(df["policy"]) - EXPERIMENTS.keys()

    if unknown:
        raise ValueError(f"Unknown policies: {unknown}")

    df["experiment"] = df["policy"].map(
        lambda p: EXPERIMENTS[p][0]
    )

    df["variant"] = df["policy"].map(
        lambda p: EXPERIMENTS[p][1]
    )

    df["series"] = df["variant"]

    mask = df["variant"] == "SpinThenPark"

    df.loc[mask, "series"] = (
        "SpinThenPark (" +
        df.loc[mask, "spins"].astype(int).astype(str) +
        ")"
    )

    return df