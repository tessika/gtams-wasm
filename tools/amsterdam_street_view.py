#!/usr/bin/env python3
"""Fetch real Amsterdam street-level imagery from free, keyless public APIs.

Pipeline (no API keys, no tokens):
  1. Geocode the address with PDOK Locatieserver (free Dutch national geocoder).
  2. Find the nearest street panorama with the Amsterdam Panorama API
     (~8M panoramas of the city, open data).
  3. Download a cropped street-level thumbnail and/or the full
     equirectangular 360 image.

Usage:
    python3 tools/amsterdam_street_view.py "Damrak 1, Amsterdam"
    python3 tools/amsterdam_street_view.py "Dam 1, Amsterdam" --full
    python3 tools/amsterdam_street_view.py "Dam 1, Amsterdam" -o out.jpg
    python3 tools/amsterdam_street_view.py --x -120.5 --z -34.0 --name Nieuwmarkt
"""

import argparse
import json
import math
import os
import sys

import requests

PDOK_FREE_URL = "https://api.pdok.nl/bzk/locatieserver/search/v3_1/free"
PANORAMA_API_URL = "https://api.data.amsterdam.nl/panorama/panoramas/"

# Bake origin: De Waag OSM centroid (same as tools/bake_gtams_a01.py).
# Game space is metres from this origin, x east, z south.
LAT0 = 52.37273788629033
LON0 = 4.900350012096773
MLAT = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
MLON = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))


def game_to_wgs(x: float, z: float) -> tuple[float, float]:
    """Convert GTAms map metres (x east, z south of De Waag) to (lon, lat)."""
    return LON0 + x / MLON, LAT0 - z / MLAT


def geocode(address: str, timeout: float = 30.0) -> tuple[float, float]:
    """Return (lon, lat) for a Dutch address via PDOK Locatieserver."""
    res = requests.get(PDOK_FREE_URL, params={"q": address, "rows": 1}, timeout=timeout)
    res.raise_for_status()
    docs = res.json()["response"]["docs"]
    if not docs:
        raise RuntimeError(f"No geocode result for {address!r}")
    # centroide_ll is a WKT point in WGS84: "POINT(lon lat)"
    lon, lat = docs[0]["centroide_ll"].replace("POINT(", "").replace(")", "").split()
    return float(lon), float(lat)


def nearest_panorama(lon: float, lat: float, radius: float = 50.0,
                     timeout: float = 30.0) -> dict:
    """Return the nearest panorama record around a WGS84 point."""
    res = requests.get(
        PANORAMA_API_URL,
        params={"near": f"{lon},{lat}", "srid": 4326, "radius": radius, "page_size": 1},
        timeout=timeout,
    )
    res.raise_for_status()
    panoramas = res.json().get("_embedded", {}).get("panoramas")
    if not panoramas:
        raise RuntimeError(
            f"No panorama within {radius} m of ({lon}, {lat}); try a larger --radius"
        )
    return panoramas[0]


def download(url: str, out_path: str, timeout: float = 120.0) -> int:
    """Stream url to out_path; returns bytes written."""
    written = 0
    with requests.get(url, stream=True, timeout=timeout) as r:
        r.raise_for_status()
        with open(out_path, "wb") as f:
            for chunk in r.iter_content(chunk_size=1 << 16):
                f.write(chunk)
                written += len(chunk)
    return written


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    loc = ap.add_mutually_exclusive_group(required=True)
    loc.add_argument("address", nargs="?", help="Dutch address, e.g. 'Damrak 1, Amsterdam'")
    loc.add_argument("--x", type=float, help="GTAms map x (metres east of De Waag)")
    ap.add_argument("--z", type=float, default=0.0, help="GTAms map z with --x (metres south)")
    ap.add_argument("--name", default=None, help="label used in cache filename (default 'street')")
    ap.add_argument("-o", "--out", default=None, help="output image path")
    ap.add_argument("--full", action="store_true",
                    help="download the full equirectangular image instead of the thumbnail")
    ap.add_argument("--radius", type=float, default=50.0, help="search radius in metres")
    ap.add_argument("--json", action="store_true", help="print panorama metadata as JSON")
    args = ap.parse_args()

    if args.address:
        lon, lat = geocode(args.address)
        where = f"{args.address!r} -> lon={lon}, lat={lat}"
    else:
        lon, lat = game_to_wgs(args.x, args.z)
        where = f"game ({args.x}, {args.z}) -> lon={lon:.7f}, lat={lat:.7f}"
    print(where)

    pano = nearest_panorama(lon, lat, radius=args.radius)
    pano_id = pano["pano_id"]
    ts = pano.get("timestamp", "?")
    print(f"Nearest panorama: {pano_id} (captured {ts})")

    if args.full:
        url = pano["_links"]["equirectangular_full"]["href"]
        default_out = "amsterdam_360.jpg"
        print("Downloading full equirectangular image (~8000x4000)...")
    else:
        url = pano["_links"]["thumbnail"]["href"]
        default_out = "amsterdam_street.jpg"
        print("Downloading cropped street-level thumbnail...")

    if args.json:
        print(json.dumps({
            "pano_id": pano_id, "timestamp": ts, "lon": lon, "lat": lat,
            "heading": pano.get("heading"), "image_url": url,
            "geometry": pano.get("geometry"),
        }, indent=2))

    # Cache under data/gtams/street/<label>.jpg so repeated lookups are cheap.
    label = args.name or (args.address or f"x{args.x:g}_z{args.z:g}").replace(" ", "_")
    slug = "".join(c if c.isalnum() or c in "-_" else "_" for c in label)
    cache_dir = os.path.join(os.path.dirname(__file__), "..", "data", "gtams", "street")
    os.makedirs(cache_dir, exist_ok=True)
    out = args.out or os.path.join(cache_dir, f"{slug}.jpg")
    n = download(url, out)
    print(f"Saved {n} bytes to {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())