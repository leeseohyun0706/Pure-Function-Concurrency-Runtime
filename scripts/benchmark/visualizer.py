import sys
from pathlib import Path
import matplotlib.pyplot as plt
from plots import render_line, PlotSpec
import pandas as pd
from enum import Enum
from loader import load_results
from metrics import runtime_metrics
from adapters import adapt_runtime
import argparse

THROUGHPUT_PLOT = PlotSpec(
    x="workers",
    y="throughput_m",
    hue="variant",
    col="complexity",
    ylabel="Million Tasks/s",
    title="Worker Scalability"
)

STEAL_SUCCESS_PLOT = PlotSpec(
    x="workers",
    y="steal_success_pct",
    hue="series",
    col="complexity",
    title="Stealing Success Rate",
    ylabel="Success (%)",
)

PARK_PLOT = PlotSpec(
    x="workers",
    y="parks_per_task",
    hue="series",
    col="complexity",
    title="Parking Frequency",
)

class Experiments (Enum) :
    StealingMode = 0
    IdleStrategy = 1
    InjectionQueue = 2
    Allocator = 3

class BenchmarkVisualizer :
    
    def __init__(self, path:Path) :
        if not path.exists() :
            raise FileNotFoundError()
        df = load_results(path)
        df = adapt_runtime(df)
        df = runtime_metrics(df)
        df = df[df["complexity"] != 0]
        self._df = df.copy()
    
    
    def render_experiment(self, experiment:Experiments) :
        if experiment == Experiments.StealingMode :
            self._render_experiment_str("stealing_mode")
        elif experiment == Experiments.IdleStrategy :
            self._render_experiment_str("idle_strategy")
        elif experiment == Experiments.InjectionQueue :
            self._render_experiment_str("injection_queue")
        elif experiment == Experiments.Allocator :
            self._render_experiment_str("allocator")
        else :
            raise TypeError("no available experiment")
    
    def _render_experiment_str(self, experiment: str) :
        render_line(self._df[self._df["experiment"] == experiment], THROUGHPUT_PLOT)
        render_line(self._df[self._df["experiment"] == experiment], STEAL_SUCCESS_PLOT)
        render_line(self._df[self._df["experiment"] == experiment], PARK_PLOT)

class VisualizerCLI :
    def __init__(self): 
        self._parser = self._build_parser()
    
    def _build_parser(self) :
        parser = argparse.ArgumentParser()
        parser.add_argument("name", default="latest", type=str)
        parser.add_argument("--result-dir", default="results/benchmarks")
        return parser
    
    def run(self, argv: list[str] | None = None) :
        args = self._parser.parse_args(argv)
        
        self._result_dir = Path(args.result_dir)
        self._name = args.name
        if not self._result_dir.exists() :
            raise FileNotFoundError(f"benchmark directory {args.result_dir} does not exist")
        
        if self._name == "latest" :
            benchmark_results = sorted(filter(lambda x : x.is_dir(), self._result_dir.iterdir()))
            self._runtime_benchmark = benchmark_results[-1] / "runtime_benchmark.json"
        else :
            self._runtime_benchmark = (self._result_dir / self._name / "runtime_benchmark.json")
            if not self._runtime_benchmark.exists() :
                raise FileNotFoundError(f"runtime benchmark {self._runtime_benchmark} does not exist")
        
        visualizer = BenchmarkVisualizer(self._runtime_benchmark)
        visualizer.render_experiment(Experiments.StealingMode)
        plt.show()

def main() :
    cli = VisualizerCLI()
    cli.run()
    
    
if __name__ == "__main__" :
    main()