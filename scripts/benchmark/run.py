import subprocess
import argparse

from dataclasses import dataclass
from pathlib import Path
from datetime import datetime

@dataclass
class BenchmarkArguments :
    bm_filter : str = ".*"
    bm_min_time : str = "1.0s"
    bm_repetitions : str = "1"
    bm_out : str = "results/benchmarks/result.json"
    bm_out_format : str = "json"
    bm_report_aggregates_only : bool = False
    bm_display_aggregates_only : bool = True

class BenchmarkRunner :
    
    def __init__(self, binary_path: Path) :
        self._binary_path = binary_path
    
    def list_benchmark(self) :
        subprocess.run([self._binary_path.resolve(), "--benchmark_list_tests"])
    
    def run_benchmark(self, args:BenchmarkArguments) :
        subprocess.run(
            [
                self._binary_path.resolve(),
                f"--benchmark_filter={args.bm_filter}",
                f"--benchmark_min_time={args.bm_min_time}",
                f"--benchmark_repetitions={args.bm_repetitions}",
                f"--benchmark_out={args.bm_out}",
                f"--benchmark_out_format={args.bm_out_format}",
                f"--benchmark_report_aggregates_only={"true" if args.bm_report_aggregates_only else "false"}",
                f"--benchmark_display_aggregates_only={"true" if args.bm_display_aggregates_only else "false"}"
            ],
        )

class BenchmarkRunnerCLI :
    
    def __init__(self) :
        self._parser = self._build_parser()
    
    def _build_parser(self) :
        parser = argparse.ArgumentParser()
        parser.add_argument(
            "--build",
            default="release"
        )
        parser.add_argument(
            "run"
        )
        parser.add_argument(
            "--out-dir",
            default="results"
        )
        parser.add_argument(
            "--filter",
            default=".*"
        )
        parser.add_argument(
            "--repetitions",
            default="5"
        )
        parser.add_argument(
            "--list",
            action="store_true"
        )
        return parser
    
    def run(self, argv:list[str]|None = None) :
        args = self._parser.parse_args(argv)
        
        self._target_binary = Path(f"build/terminal/{args.build}/benchmarks/{args.run}")
        if not self._target_binary.exists() :
            raise FileNotFoundError(f"target binary path {str(self._target_binary)} does not exist.")
        
        self._runner = BenchmarkRunner(self._target_binary)
        if args.list :
            self._runner.list_benchmark()
            return
        
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")

        output_dir = Path(args.out_dir) / "benchmarks" / timestamp
        output_dir.mkdir(parents=True, exist_ok=True)

        bm_args = BenchmarkArguments(
            bm_out=str(output_dir.resolve() / f"{args.run}.json"),
            bm_filter=args.filter,
            bm_repetitions=args.repetitions
        )
        
        self._runner.run_benchmark(
            bm_args
        )


def main() :
    
    cli = BenchmarkRunnerCLI()
    cli.run()


if __name__ == "__main__" :
    main()