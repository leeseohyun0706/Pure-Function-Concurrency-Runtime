
from pathlib import Path
import matplotlib.pyplot as plt
from plots import render_dashboard
import pandas as pd
from loader import load_results
from metrics import runtime_metrics
from adapters import adapt_runtime
import argparse

from experiments import Experiments, DASHBOARDS
class BenchmarkVisualizer :
    
    def __init__(self, path:Path) :
        if not path.exists() :
            raise FileNotFoundError()
        df = load_results(path)
        df = adapt_runtime(df)
        df = runtime_metrics(df)
        self._df = df.copy()
    
    
    def render_experiment(self, experiment:Experiments) :
        df = self._df[
            self._df["experiment"] == experiment.value
        ]

        return render_dashboard(
            df,
            DASHBOARDS[experiment]
        )
    
    def render_all(self) :
        available = set(self._df["experiment"])
        
        return {
            experiment: self.render_experiment(experiment)
            for experiment in Experiments
            if experiment.value in available
        }


class VisualizerCLI :
    def __init__(self): 
        self._parser = self._build_parser()
    
    def _build_parser(self) :
        parser = argparse.ArgumentParser()
        parser.add_argument("name", default="latest", type=str)
        parser.add_argument("--result-dir", default="results/benchmarks")
        parser.add_argument("--experiment", choices=["all", *[e.value for e in Experiments]], default="all")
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
        
        if args.experiment == "all" :
            visualizer.render_all()
        else :
            visualizer.render_experiment(Experiments(args.experiment))
        
        plt.show()

def main() :
    cli = VisualizerCLI()
    cli.run()
    
    
if __name__ == "__main__" :
    main()