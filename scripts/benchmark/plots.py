from dataclasses import dataclass
import seaborn as sns
import pandas as pd
import matplotlib.pyplot as plt

@dataclass(frozen=True)
class PlotSpec:
    y: str
    ylabel: str = ""
    x: str = "workers"
    hue: str | None = "series"

@dataclass(frozen=True)
class DashboardSpec :
    title: str
    plots: tuple[PlotSpec, ...]
    col: str = "complexity"

def render_line(ax,
                df: pd.DataFrame,
                spec: PlotSpec,
                series: list[str],
                legend: bool = False
                ) :
    if df[spec.y].isna().all():
        ax.text(0.5, 0.5, "N/A", transform=ax.transAxes, ha="center")
    
    sns.lineplot(
        ax=ax,
        data=df,
        x=spec.x,
        y=spec.y,
        hue=spec.hue,
        hue_order=series,
        estimator="median",
        errorbar=None if spec.y == "cv_pct"
                      else ("pi", 50),
        marker="o",
        legend=legend
    )
    ax.grid(axis="y", alpha=0.2)

def render_dashboard(
    df: pd.DataFrame,
    spec: DashboardSpec
):
    if df.empty:
        raise ValueError("No benchmark data")

    columns = sorted(df[spec.col].unique())
    
    series = (
        df.sort_values(["variant", "spins"])
          ["series"]
          .unique()
          .tolist()
    )

    nrows = len(spec.plots)
    ncols = len(columns)

    fig, axes = plt.subplots(
        nrows=nrows,
        ncols=ncols,
        figsize=(4.5 * ncols, 2.8 * nrows + 1),
        sharex=True,
        sharey="row",
        squeeze=False,
        layout="constrained"
    )

    fig.suptitle(
        spec.title,
        fontsize=18,
        fontweight="bold"
    )

    for col, value in enumerate(columns):

        subset = df[df[spec.col] == value]

        axes[0, col].set_title(
            f"{spec.col.capitalize()} = {value:g}"
        )

        for row, plot in enumerate(spec.plots):

            ax = axes[row, col]

            render_line(
                ax,
                subset,
                plot,
                series,
                legend=(row == 0 and col == 0)
            )

            ax.set_ylabel(
                plot.ylabel if col == 0 else ""
            )

            ax.set_xlabel(
                "Workers" if row == nrows - 1 else ""
            )

    axes[0, 0].set_xticks(
        sorted(df["workers"].unique())
    )

    handles, labels = (
        axes[0, 0].get_legend_handles_labels()
    )

    legend = axes[0, 0].get_legend()

    if legend:
        legend.remove()

        fig.legend(
            handles,
            labels,
            loc="outside lower center",
            ncols=len(series)
        )

    return fig