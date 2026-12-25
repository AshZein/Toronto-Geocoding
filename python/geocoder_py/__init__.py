from __future__ import annotations

import csv
from pathlib import Path
from ._core import geocode_csv as _geocode_csv

__all__ = ["geocode_csv"]


def _resolve_col(csv_path: Path, key: int | str) -> int:
    if isinstance(key, int):
        return key
    with csv_path.open(newline="", encoding="utf-8-sig") as f:
        header = next(csv.reader(f), [])
    try:
        return header.index(key)
    except ValueError as exc:
        raise KeyError(f"Column {key!r} not found in {csv_path}") from exc


def geocode_csv(
    input_csv: str | Path,
    output_csv: str | Path,
    primary_key: int | str = 0,
    *,
    centreline_path: str | Path = "data/toronto_centreline.gpkg",
    address_points_path: str | Path = "data/address_points.gpkg",
    secondary_key: int | str | None = None,
    num_workers: int = 4,
) -> Path:
    in_path = Path(input_csv)
    out_path = Path(output_csv)

    primary_idx = _resolve_col(in_path, primary_key)
    secondary_idx = -1 if secondary_key is None else _resolve_col(in_path, secondary_key)
    print(f"Geocoding {in_path} -> {out_path} using {num_workers} workers")
    print(f"Primary key column index: {primary_idx}")
    print(f"Secondary key column index: {secondary_idx}")
    ok = _geocode_csv(
        str(centreline_path),
        str(address_points_path),
        str(in_path),
        str(out_path),
        primary_idx,
        secondary_idx,
        num_workers,
    )
    if not ok:
        raise RuntimeError(f"Geocoding failed for {in_path}")
    return out_path