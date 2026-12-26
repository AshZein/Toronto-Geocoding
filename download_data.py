import pathlib
import requests
import os

base_url = "https://ckan0.cf.opendata.inter.prod-toronto.ca"

def download_toronto_gpkg(package_id, output_filepath):
    file_path = os.path.abspath(output_filepath)
    if os.path.isfile(file_path):
        print(f"file {output_filepath} exists!")
        return
    
    
    print(f"\nQuerying metadata for package: {package_id}...")
    url = base_url + "/api/3/action/package_show"
    params = {"id": package_id}
    
    response = requests.get(url, params=params)
    response.raise_for_status()
    package = response.json()

    if not package.get("success"):
        print(f"Error: Failed to retrieve package metadata for {package_id}")
        return

    # Search through resources to find the GeoPackage (.gpkg) file link
    gpkg_url = None
    for resource in package["result"]["resources"]:
        fmt = resource.get("format", "").upper()
        res_url = resource.get("url", "")
        
        if fmt == "GPKG" or res_url.endswith(".gpkg"):
            gpkg_url = res_url
            break

    if not gpkg_url:
        print(f"Error: Could not find a GeoPackage resource for {package_id}")
        return

    print(f"Found GeoPackage URL: {gpkg_url}")
    print(f"Downloading to {output_filepath}...")

    # Stream download the file
    res = requests.get(gpkg_url, stream=True)
    res.raise_for_status()

    output_path = pathlib.Path(output_filepath)
    output_path.parent.mkdir(parents=True, exist_ok=True)

    with open(output_path, "wb") as f:
        for chunk in res.iter_content(chunk_size=8192):
            f.write(chunk)
            
    print(f"Successfully downloaded: {output_filepath}")

if __name__ == "__main__":
    # 1. Download Toronto Centreline GeoPackage
    download_toronto_gpkg("toronto-centreline-tcl", "data/toronto_centreline.gpkg")

    # 2. Download Address Points GeoPackage
    download_toronto_gpkg("address-points-municipal-toronto-one-address-repository", "data/address_points.gpkg")