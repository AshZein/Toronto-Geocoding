from __future__ import annotations

from pathlib import Path
from ._core import GeocodingEngine, geocode_csv as _geocode_csv

__all__ = ["Geocoder", "geocode_csv"]


class Geocoder:
    """Thin wrapper around the C++20/GDAL GeocodingEngine."""

    def __init__(self, centreline_path: str | Path, address_points_path: str | Path) -> None:
        self.centreline_path = Path(centreline_path)
        self.address_points_path = Path(address_points_path)
        self._engine = GeocodingEngine()
        if not self._engine.initialize(str(self.centreline_path), str(self.address_points_path)):
            raise RuntimeError(
                f"Failed to initialize GeocodingEngine from "
                f"{self.centreline_path} and {self.address_points_path}"
            )


def geocode_csv(
    input_csv: str | Path,
    output_csv: str | Path,
    primary_key: str,
    *,
    centreline_path: str | Path = "data/toronto_centreline.gpkg",
    address_points_path: str | Path = "data/address_points.gpkg",
    secondary_key: str = "",
    num_workers: int = 4,
) -> Path:
    in_path = Path(input_csv)
    out_path = Path(output_csv)
    ok = _geocode_csv(
        str(centreline_path),
        str(address_points_path),
        str(in_path),
        str(out_path),
        primary_key,
        secondary_key,
        num_workers,
    )
    if not ok:
        raise RuntimeError(f"Geocoding failed for {in_path}")
    return out_path