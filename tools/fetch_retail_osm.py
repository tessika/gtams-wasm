#!/usr/bin/env python3
"""Every named shop, cafe, bar, restaurant and supermarket of the built map from OpenStreetMap (ODbL):
data/gtams/retail_osm.json, a compact list [kind, name, brand, street, number, postcode, x, z, cuisine]."""
import json, math, os, urllib.parse, urllib.request
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
LAT0, LON0 = 52.37273788629033, 4.900350012096773
import sys
# no argument: the whole centre again. "S,W,N,E": only that box, added to what is there (nothing old changes)
B = f"({sys.argv[1]})" if len(sys.argv) > 1 else "(52.3570,4.8630,52.3850,4.9060)"
Q = f'[out:json][timeout:90];(nwr["shop"]["name"]{B};nwr["amenity"~"^(cafe|bar|pub|restaurant|fast_food|ice_cream|nightclub|casino|cinema|theatre|pharmacy|bank|stripclub|brothel)$"]["name"]{B};nwr["leisure"~"adult_gaming_centre|amusement_arcade|fitness_centre"]["name"]{B};);out center tags;'
for host in ("https://overpass-api.de/api/interpreter", "https://overpass.kumi.systems/api/interpreter"):
    try:
        r = urllib.request.Request(host, urllib.parse.urlencode({"data": Q}).encode(), {"User-Agent": "gtams-baker"})
        E = json.load(urllib.request.urlopen(r, timeout=100))["elements"]
        break
    except Exception as e:
        print(host, e)
out = []
for e in E:
    t = e["tags"]; c = e.get("center", e)
    x = (c["lon"] - LON0) * 111320 * math.cos(math.radians(LAT0)); z = (LAT0 - c["lat"]) * 111320
    kind = t.get("shop") or t.get("amenity") or t.get("leisure")
    out.append([kind, t["name"], t.get("brand", ""), t.get("addr:street", ""), t.get("addr:housenumber", ""), t.get("addr:postcode", ""), round(x, 1), round(z, 1), t.get("cuisine", "")])
if len(sys.argv) > 1:
    old = json.load(open(os.path.join(ROOT, "data/gtams/retail_osm.json"))); seen = {(q[0], q[1], q[6], q[7]) for q in old}
    out = old + [q for q in out if (q[0], q[1], q[6], q[7]) not in seen]
out.sort(key=lambda q: (q[0], q[1], q[6]))
with open(os.path.join(ROOT, "data/gtams/retail_osm.json"), "w") as f:
    f.write("[\n" + ",\n".join(json.dumps(q, ensure_ascii=False) for q in out) + "\n]\n")
print(len(out))
