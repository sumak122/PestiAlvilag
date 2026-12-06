"""Cut the west strip of the map (the Belváros out to the Danube) from raw
OpenStreetMap downloads and keep only what stood there in 1932.

The prototype area (`source/blaha_test_area.osm`) starts at 19.066 E. Act 2
plays on the Pest Danube quay, so the map grows west to the river: the inner
Erzsébetváros and Terézváros north of Rákóczi út, the Belváros, and the inner
Ferencváros down to the Fővámház and the Közraktárak, from Lánchíd in the
north to Fővám tér and the warehouses in the south.

What is kept and what goes:

- everything on the Pest side of the river bank (the riverbank polygon's
  Pest side, way 813695394, which is also written out, tagged
  `pesti:bank=pest`, for osm_to_graybox.py to cut the water and the lower
  quay from; the Buda bank's ways go out too, tagged `pesti:bank=buda`);
- not the bridges: the game builds the 1932 bridges itself (Lánchíd, the
  1903 chain Erzsébet híd, Ferenc József híd);
- not the roads along the lower quay: in 1932 that was a working quay for
  barges with no traffic, which the game builds itself;
- not small roofs, kiosks, containers and building sites, nor the buildings
  listed in MODERN; other houses built after 1932 become plain houses;
- today's street names are put back to the 1932 ones in osm_to_graybox.py
  (RENAMED_1932).

The output is read by osm_to_graybox.py next to the main area:

    python west_strip.py raw1.osm raw2.osm ... source/west_strip.osm

The raw files were downloaded on 2026-12-04 from
https://api.openstreetmap.org/api/0.6/map?bbox=... (four boxes covering
19.042-19.0665 E, 47.482-47.501 N) and a fifth for the Buda bank
(19.035-19.042 E, 47.480-47.504 N).
"""

import argparse
import math
import xml.etree.ElementTree as ET

# The strip, as an OSM bounds box.
STRIP = {"minlat": 47.4825, "minlon": 19.0440, "maxlat": 47.5005, "maxlon": 19.0660}

# Same origin and projection as osm_to_graybox.py, in metres (x east, y north).
LAT0, LON0 = 47.49655, 19.07040

# The Pest bank of the Danube (an outer way of the riverbank multipolygon),
# and the Buda bank's ways, south to north.
PEST_BANK = "813695394"
BUDA_BANK = ["361815755", "293068537"]

# Roads on the lower quay (the alsó rakpart), dropped by name.
LOWER_QUAY_ROADS = {
    "Id. Antall József rakpart", "Jane Haining rakpart", "Salkaházi Sára rakpart",
    "Friedrich Born rakpart", "Raoul Wallenberg rakpart",
}
# How far (m) inland of the bank a road counts as on the lower quay.
LOWER_QUAY_REACH = 32.0

DROP_BUILDING_KINDS = {"roof", "kiosk", "container", "construction", "ship", "toilets", "transportation"}

# Buildings too new for 1932, by OSM id (w way, r relation), with the year.
# These stand where 1932 had open ground; other later houses stay as plain
# houses of the default height (make_plain_if_new), since older houses stood
# on their plots.
MODERN = {
    "w386319234",   # Budapest Eye big wheel on Erzsébet tér (2013)
    "w475732515",   # Rakéta pavilion on Erzsébet tér (later)
    "w57716767",    # Erzsébet tér bus station (1949), on the square's garden
}
# Tags taken off a later house: its height and name.
NEW_HOUSE_TAGS = {"height", "building:levels", "roof:levels", "roof:height", "name", "start_date"}
# Name parts of buildings too new for 1932.
MODERN_NAMES = ("Bálna", "Óriáskerék", "Akvárium", "Design Terminál")


def project(lat, lon):
    phi = math.radians(LAT0)
    m_lat = 111132.92 - 559.82 * math.cos(2 * phi) + 1.175 * math.cos(4 * phi)
    m_lon = 111412.84 * math.cos(phi) - 93.5 * math.cos(3 * phi)
    return ((lon - LON0) * m_lon, (lat - LAT0) * m_lat)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("raw", nargs="+")
    ap.add_argument("out")
    args = ap.parse_args()

    nodes, ways, relations = {}, {}, {}
    for path in args.raw:
        root = ET.parse(path).getroot()
        for n in root.iter("node"):
            nodes[n.get("id")] = n
        for w in root.iter("way"):
            ways[w.get("id")] = w
        for r in root.iter("relation"):
            relations[r.get("id")] = r

    def tags_of(e):
        return {t.get("k"): t.get("v") for t in e.findall("tag")}

    def xy(ref):
        n = nodes[ref]
        return project(float(n.get("lat")), float(n.get("lon")))

    def points(w):
        return [xy(r) for r in (nd.get("ref") for nd in w.iter("nd")) if r in nodes]

    x0, y0 = project(STRIP["minlat"], STRIP["minlon"])
    x1, y1 = project(STRIP["maxlat"], STRIP["maxlon"])

    # The bank, north to south, with a few hundred metres to spare.
    bank = [xy(nd.get("ref")) for nd in ways[PEST_BANK].iter("nd") if nd.get("ref") in nodes]
    bank = [p for p in bank if y0 - 400 < p[1] < y1 + 400]

    def bank_x(y):
        """Where the bank is at this northing (m east), from the nearest pair."""
        best = None
        for (ax, ay), (bx, by) in zip(bank, bank[1:]):
            if min(ay, by) <= y <= max(ay, by) and ay != by:
                x = ax + (y - ay) * (bx - ax) / (by - ay)
                best = x if best is None else max(best, x)
        return best

    def dist_to_bank(p):
        best = 1e9
        for (ax, ay), (bx, by) in zip(bank, bank[1:]):
            dx, dy = bx - ax, by - ay
            t = max(0.0, min(1.0, ((p[0] - ax) * dx + (p[1] - ay) * dy) / (dx * dx + dy * dy or 1)))
            best = min(best, math.hypot(p[0] - ax - t * dx, p[1] - ay - t * dy))
        return best

    def on_pest_side(p):
        bx = bank_x(p[1])
        return bx is not None and p[0] > bx

    def in_strip(p):
        return x0 <= p[0] <= x1 and y0 <= p[1] <= y1

    def keep_shape(pts, t):
        """A way or relation outline inside the strip, on the Pest side."""
        mid = (sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts))
        if not any(in_strip(p) for p in pts) or not on_pest_side(mid):
            return False
        b = t.get("building")
        if b:
            if b in DROP_BUILDING_KINDS:
                return False
            if any(part in t.get("name", "") for part in MODERN_NAMES):
                return False
        if t.get("bridge") == "yes" or t.get("man_made") == "bridge":
            return False
        if t.get("highway") and (t.get("name") in LOWER_QUAY_ROADS
                                 or all(dist_to_bank(p) < LOWER_QUAY_REACH for p in pts)):
            return False
        if t.get("railway") in ("tram", "rail", "subway", "light_rail"):
            return False  # 1932 tracks come from trams_1932.py
        return True

    def make_plain_if_new(e):
        """A house put up after 1932 mostly stands where an older one stood:
        keep its footprint as a plain house of the default height."""
        t = tags_of(e)
        year = t.get("start_date", "")[:4]
        if t.get("building") and year.isdigit() and int(year) > 1932:
            for tag in [tg for tg in e.findall("tag") if tg.get("k") in NEW_HOUSE_TAGS]:
                e.remove(tag)

    kept = []
    for wid, w in ways.items():
        if wid == PEST_BANK or wid in BUDA_BANK:
            continue
        t = tags_of(w)
        pts = points(w)
        if not t or len(pts) < 2 or "w" + wid in MODERN:
            continue
        if keep_shape(pts, t):
            make_plain_if_new(w)
            kept.append(w)

    kept_rels = []
    for rid, r in relations.items():
        t = tags_of(r)
        if t.get("type") != "multipolygon" or "r" + rid in MODERN:
            continue
        if not (t.get("building") or t.get("leisure") or t.get("landuse")):
            continue
        members = [ways[m.get("ref")] for m in r.iter("member") if m.get("type") == "way" and m.get("ref") in ways]
        pts = [p for w in members for p in points(w)]
        if pts and keep_shape(pts, t):
            make_plain_if_new(r)
            kept_rels.append((r, members))

    out = ET.Element("osm", {"version": "0.6", "generator": "west_strip.py"})
    ET.SubElement(out, "bounds", {k: f"{v:.7f}" for k, v in STRIP.items()})
    all_ways = {w.get("id"): w for w in kept}
    for _, members in kept_rels:
        for w in members:
            all_ways.setdefault(w.get("id"), w)
    bank_ways = [(ways[PEST_BANK], "pest")] + [(ways[b], "buda") for b in BUDA_BANK]
    refs = sorted({nd.get("ref") for w in list(all_ways.values()) + [b for b, _ in bank_ways]
                   for nd in w.iter("nd") if nd.get("ref") in nodes}, key=int)
    for r in refs:
        n = nodes[r]
        ET.SubElement(out, "node", {"id": r, "lat": n.get("lat"), "lon": n.get("lon")})
    for wid in sorted(all_ways, key=int):
        w = all_ways[wid]
        e = ET.SubElement(out, "way", {"id": wid})
        for nd in w.iter("nd"):
            if nd.get("ref") in nodes:
                ET.SubElement(e, "nd", {"ref": nd.get("ref")})
        # Member-only ways (outlines of kept relations) keep no tags of their own
        # unless they were kept on their own.
        if w in kept:
            for k, v in tags_of(w).items():
                ET.SubElement(e, "tag", {"k": k, "v": v})
    for bank_way, side in bank_ways:
        e = ET.SubElement(out, "way", {"id": bank_way.get("id")})
        for nd in bank_way.iter("nd"):
            if nd.get("ref") in nodes:
                ET.SubElement(e, "nd", {"ref": nd.get("ref")})
        ET.SubElement(e, "tag", {"k": "pesti:bank", "v": side})
    for r, members in sorted(kept_rels, key=lambda rm: int(rm[0].get("id"))):
        e = ET.SubElement(out, "relation", {"id": r.get("id")})
        for m in r.iter("member"):
            if m.get("type") == "way" and m.get("ref") in all_ways:
                ET.SubElement(e, "member", {"type": "way", "ref": m.get("ref"), "role": m.get("role")})
        for k, v in tags_of(r).items():
            ET.SubElement(e, "tag", {"k": k, "v": v})
    ET.indent(out, space=" ")
    ET.ElementTree(out).write(args.out, encoding="utf-8", xml_declaration=True)
    print(f"{len(kept)} ways, {len(kept_rels)} relations, {len(refs)} nodes")


if __name__ == "__main__":
    main()
