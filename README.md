# Toronto-Geocoding

A geocoder takes a street address such as 123 MAIN ST and determines a numerical positional representation of it, for example coordinates (longitude, latitude). This geocoder determines the coordinate of a valid address in the City of Toronto by approximation, using validated and existing data points provided by the city. Having datasets with data points that are labeled with location data opens up the data for more forms of data analysis (e.g. regional trends, geographic distribution of data, etc.) which wouldnt be possible without it. 

This geocoder relies on two datasets which are provided by the City of Toronto and are listed below:
- Address Points (Municipal) - Toronto One Address Repository
    - Contains over 500,000 addresses found within the City of Toronto
    - Each address point is described with a series of attributes including street number, street name, address type, feature class and real world coordinates.
    - https://open.toronto.ca/dataset/address-points-municipal-toronto-one-address-repository/
- Toronto Centreline (TCL)
    - A dataset where each entry represents streets/roads, walkways, rivers, railways, and highways.
    - Each line segment is described with a series of attributes including a unique identifier, name, feature code, and address ranges.
    - https://open.toronto.ca/dataset/toronto-centreline-tcl/

This geocoder works by inerpolation using the existing address to coordinate maps provided by the Address Points and Centreline datasets. 

## Building

### Prerequisites
* A C++20-capable compiler (`g++` or `clang++`)
* **CMake** (3.16 or newer)
* **GDAL** development headers and libraries (`GDAL::GDAL`)

### Data Dependencies
This program relies on two GeoPackage (.gpkg) files from the City of Toronto open data site.
* Address Points: https://open.toronto.ca/dataset/address-points-municipal-toronto-one-address-repository/
* Toronto Centreline: https://open.toronto.ca/dataset/toronto-centreline-tcl/
The two .gpkg files must be placed in a folder in the root directory called data

Or you can run the download_data.py script 
```
python3 download_data.py
```


### Install Dependencies

* **Ubuntu / Debian:**
  ```bash
  sudo apt-get update
  sudo apt-get install -y build-essential cmake libgdal-dev
* **macOS:**
  ```
  brew install cmake gdal
### Compiling
```
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
```
Sanity Check
```
./build/geocoder
```
### Usage
```
geocoder <input_csv> <output_csv> <primary_key> [-s <secondary_key>] [-t <num_workers>]
```
input_csv: path to the csv to be geocoded
output_csv: path to destination csv
primary_key: column header for the column containing the addresses to be geocoded
secondary_key: supplemental key for alternate forms of geocoding (UNIMPLEMENTED)
num_workers: number of threads to use for processing the csv

## Python API

The Python package builds the native extension with CMake. Install the package
from the repository root (this compiles the extension and installs it into the
active Python environment):

```bash
python3 -m pip install -e .
```

This requires Python 3.10 or newer, a C++20 compiler, CMake, and GDAL
development libraries. The build dependencies, including `pybind11`, are
installed automatically by pip.

Use `geocode_csv` to geocode an input CSV. `primary_key` can be a column name
or a zero-based column index:

```python
from geocoder_py import geocode_csv

geocode_csv(
    "input.csv",
    "output.csv",
    primary_key="ADDRESS",
    num_workers=4,
)
```
### Single-Point Geocoding (`Geocoder`)

Use `Geocoder` when you want to keep a `GeocodingEngine` instance initialized in memory and look up individual addresses without reloading the GeoPackage datasets on every call:

```python
from geocoder_py import Geocoder

geocoder = Geocoder(
    centreline_path="data/toronto_centreline.gpkg",
    address_points_path="data/address_points.gpkg",
)

lon, lat = geocoder.geocode_point("298 RICHMOND ST W")
print(f"{lon:.6f}, {lat:.6f}")
```
Batching calls. Using geocode_csv for larger datasets is much faster, by taking advantage of multiple threads and data streams.
```python
from geocoder_py import Geocoder

addresses = [
    "298 RICHMOND ST W",
    "208 ADELAIDE ST W",
    "2460 WESTON RD",
]

geocoder = Geocoder()
coords = [geocoder.geocode_point(addr) for addr in addresses]
```
By default, the API loads `data/toronto_centreline.gpkg` and
`data/address_points.gpkg`, relative to the current working directory. Pass
`centreline_path` and `address_points_path` to use datasets at other locations.
The function returns the output path and raises `RuntimeError` if geocoding
fails.

