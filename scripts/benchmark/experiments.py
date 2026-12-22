
from enum import Enum
from plots import PlotSpec, DashboardSpec

class Experiments (Enum) :
    StealingMode = "stealing_mode"
    IdleStrategy = "idle_strategy"
    InjectionQueue = "injection_queue"
    Allocator = "allocator"


THROUGHPUT = PlotSpec(
    "throughput_m",
    "Million Tasks/s"
)

STEAL_SUCCESS = PlotSpec(
    "steal_success_pct",
    "Steal Success (%)"
)

STEAL_ATTEMPTS = PlotSpec(
    "steals_per_task",
    "Steal Attempts / Task"
)

PARK_FREQUENCY = PlotSpec(
    "parks_per_task",
    "Parks / Task"
)

THROUGHPUT_CV = PlotSpec(
    "cv_pct",
    "Throughput CV (%)"
)


DASHBOARDS = {
    Experiments.StealingMode: DashboardSpec(
        title="Work Stealing Performance",
        plots=(
            THROUGHPUT,
            STEAL_SUCCESS,
            STEAL_ATTEMPTS,
        )
    ),

    Experiments.IdleStrategy: DashboardSpec(
        title="Worker Idle Strategy",
        plots=(
            THROUGHPUT,
            PARK_FREQUENCY,
            STEAL_ATTEMPTS,
        )
    ),

    Experiments.InjectionQueue: DashboardSpec(
        title="Injection Queue Performance",
        plots=(
            THROUGHPUT,
            THROUGHPUT_CV,
        )
    ),

    Experiments.Allocator: DashboardSpec(
        title="Task Allocator Performance",
        plots=(
            THROUGHPUT,
            THROUGHPUT_CV,
        )
    ),
}
