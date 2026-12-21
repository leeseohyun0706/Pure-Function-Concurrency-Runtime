from dataclasses import dataclass
import seaborn as sns


@dataclass(frozen=True)
class PlotSpec:
    x: str
    y: str
    hue: str | None = None
    col: str | None = None
    title: str = ""
    ylabel: str = ""


def render_line(df, spec: PlotSpec):
    grid = sns.relplot(
        data=df,
        kind="line",
        x=spec.x,
        y=spec.y,
        hue=spec.hue,
        col=spec.col,
        estimator="median",
        errorbar=("pi", 50),
        marker="o",
        facet_kws={"sharey": True},
    )

    grid.set_axis_labels(spec.x, spec.ylabel or spec.y)
    grid.figure.suptitle(spec.title)
    grid.figure.tight_layout()

    return grid.figure