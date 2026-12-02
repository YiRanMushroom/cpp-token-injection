#!/usr/bin/env python3
"""Markdown tables from run.py's results.json (and timereport.json if present).

    python3 report.py OUTDIR > tables.md
"""

import json
import os
import sys

TITLES = {
    "w1_accessors": "1. Accessors (N structs x 4 fields, get/set each)",
    "w2_enum": "2. Enum to string (N enums x 8 enumerators)",
    "w3_macro": "3a. Macro calls (N calls of sq)",
    "w3c_chain": "3b. Receiver chains (N/10 sites, chains of 8)",
    "w3p_println": "3c. println! (N calls)",
    "w4_template": "4. Function template with a dependent macro call (N instantiations)",
    "w5_body": "5. Token reflections: wrap N function bodies",
    "w6_visit": "6. Variant of 40 alternatives, N visit sites with distinct lambdas",
    "w7_hash": "7. Derive-style hash (N classes in unordered_set)",
}


def cell(r):
    if r is None:
        return ""
    if r["status"] == "ok":
        one = "*" if r.get("runs", 3) < 3 else ""
        return f"{r['wall']:.2f} / {r['cpu']:.2f} s{one}, {r['rss_mb']:.0f} MB"
    if r["status"] == "skipped":
        return "skipped"
    return r["status"]


def slope(rows):
    ok = [r for r in rows if r and r["status"] == "ok"]
    if len(ok) < 2:
        return None
    a, b = ok[-2], ok[-1]
    dn = b["n"] - a["n"]
    return ((b["wall"] - a["wall"]) / dn * 1000, (b["rss_mb"] - a["rss_mb"]) / dn * 1024,
            (b["cpu"] - a["cpu"]) / dn * 1000)


def main():
    outdir = sys.argv[1]
    res = json.load(open(os.path.join(outdir, "results.json")))
    tr_path = os.path.join(outdir, "timereport.json")
    tr = json.load(open(tr_path)) if os.path.exists(tr_path) else {}
    by_w = {}
    for r in res:
        by_w.setdefault(r["workload"], []).append(r)
    order = [w for w in TITLES if w in by_w]
    for w in order:
        rs = by_w[w]
        variants = []
        for r in rs:
            if r["variant"] not in variants:
                variants.append(r["variant"])
        variants.sort(key=lambda v: ("HFPT".index(v[0]), v))
        ns = sorted({r["n"] for r in rs})
        get = {(r["variant"], r["n"]): r for r in rs}
        print(f"### {TITLES[w]}\n")
        loads = [r for r in rs if r["status"] == "ok" and "load_before" in r]
        if loads:
            first = min(loads, key=lambda r: (r["n"], r["file"]))
            print(f"Load average before the first compile: {first['load_before']:.1f}; "
                  f"range over this workload {min(r['load_before'] for r in loads):.1f} to "
                  f"{max(r['load_before'] for r in loads):.1f}. Cells: wall / user+sys seconds, peak RSS.\n")
        print("| N | " + " | ".join(variants) + " |")
        print("|---:|" + "---:|" * len(variants))
        for n in ns:
            print(f"| {n} | " + " | ".join(cell(get.get((v, n))) for v in variants) + " |")
        sl = {v: slope([get.get((v, n)) for n in ns]) for v in variants}
        print("| per item | " + " | ".join(
            f"{s[0]:.2f} / {s[2]:.2f} ms, {s[1]:.0f} KB" if s else "" for s in (sl[v] for v in variants)) + " |")
        h = sl.get("H")
        if h and h[2] > 0:
            print("| cpu slope vs H | " + " | ".join(
                f"{sl[v][2] / h[2]:.1f}x" if sl[v] else "" for v in variants) + " |")
        print()
        descs = {}
        for r in rs:
            descs[r["variant"]] = r["desc"]
        print("; ".join(f"**{v}**: {descs[v]}" for v in variants) + ".\n")
        for key, t in tr.items():
            if key.startswith(w + "/"):
                ph = ", ".join(f"{p['phase'][6:]} {p['wall']:.1f} s" for p in t.get("phases", []) if p["wall"] >= 0.05)
                top = ", ".join(f"{p['phase']} {p['wall']:.1f} s" for p in t["top"][:5])
                print(f"`-ftime-report`, {key.split('/')[1]} at N={t['n']}: total {t['total']} s ({ph}); "
                      f"top timers: {top}.\n")
    if "w8_baseline" in by_w:
        print("### 8. Fixed costs\n")
        print("| TU | wall | user+sys | max RSS | load before |")
        print("|---|---:|---:|---:|---:|")
        for r in by_w["w8_baseline"]:
            if r["status"] == "ok":
                print(f"| {r['desc']} | {r['wall']:.2f} s | {r['cpu']:.2f} s | {r['rss_mb']:.0f} MB "
                      f"| {r.get('load_before', 0):.1f} |")
            else:
                print(f"| {r['desc']} | {r['status']} | | | |")
        print()


if __name__ == "__main__":
    main()
