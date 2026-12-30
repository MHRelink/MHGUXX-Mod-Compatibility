"""Compare two captures by module identity and relative order, never by session handles."""
from collections import Counter
from itertools import combinations

from diagnose import diagnose
from observed import groups, subtract
from registry import ensure, same_field


def difference(before, after):
    left, right = Counter(before), Counter(after)
    return {"only_a": sorted((left - right).elements()), "only_b": sorted((right - left).elements())}


def hook_key(h):
    return (*h.record()[:5], h.scope)


def stat_key(stat):
    # Only anomalous counters are retained by the reader. Session-local IDs
    # and ordinary call volume change between runs even with identical routing.
    return (stat["region"], stat["offset"] or "", stat["phase"], stat["priority"], stat["scope"],
            stat.get("last", {}).get("owner", ""), stat["errors"], stat["missed"],
            stat["skip"], stat["no_next"])


def module_delta(a, b, compare_stats):
    changes = {}
    for key in ("state", "version", "kind", "batch", "accepted_batches", "batch_rc",
                "notes_incomplete", "native_abi", "hooks_disabled", "other_sites"):
        left, right = a.get(key), b.get(key)
        if not same_field(key, left, right):
            changes[key] = [left, right]
    for key in ("hooks", "effective", "reservations", "bank_styles", "observed"):
        if key == "observed" and not compare_stats:
            continue
        left, right = a.get(key, ()), b.get(key, ())
        if key in {"hooks", "effective"}:
            left, right = map(hook_key, left), map(hook_key, right)
        elif key == "observed":
            left, right = map(stat_key, left), map(stat_key, right)
        diff = difference(left, right)
        if diff["only_a"] or diff["only_b"]:
            changes[key] = diff
    claims_a, claims_b = [groups((k, n, n) for k, n in row.get("claims", ())) for row in (a, b)]
    if claims_a != claims_b:
        changes["claims"] = {"only_a": subtract(claims_a, claims_b), "only_b": subtract(claims_b, claims_a)}
    return changes


def event_counts(events):
    counts = Counter()
    for event in events:
        # A short circuit can refer to a removed hook. The owner and location
        # are stable across sessions, whereas a handle is not.
        key = tuple(sorted((k, v) for k, v in event.items() if k not in {"handle", "occurrences"}))
        counts[key] += event.get("occurrences", 1)
    return counts


def loaded(rows):
    return [m["id"] for m in sorted((m for m in rows.values() if m["state"] == "loaded"),
                                    key=lambda m: m["order"])]


def compare_orders(catalog, pairs, known, first, second, ids=None):
    ha, a, _ = first
    hb, b, _ = second
    all_ids = a.keys() | b.keys()
    selected = all_ids if ids is None else set(ids)
    ensure(ids is None or len(ids) == len(selected), "duplicate selected ID")
    ensure(selected <= all_ids, "module absent from both snapshots")
    # A missing or failed module is itself a useful difference. A failed
    # module has no order, so never infer its position from the JSON array.
    first_report = diagnose(catalog, pairs, known, first, sorted(selected & a.keys()))
    second_report = diagnose(catalog, pairs, known, second, sorted(selected & b.keys()))
    order_a, order_b = loaded(a), loaded(b)
    ranks = {k: n for n, k in enumerate(order_b)}
    # A single ID means "this module vs its peers". Two or more IDs narrow
    # the order check to that set, without dropping related conflict evidence.
    both = [k for k in order_a if k in ranks and (len(selected) == 1 or k in selected)]
    reversed_pairs = [[x, y] for x, y in combinations(both, 2)
                      if ranks[x] > ranks[y] and selected.intersection((x, y))]
    host_changes = {k: [ha[k], hb[k]] for k in ha if ha[k] != hb[k]}
    changed_inputs = []
    for k in sorted(all_ids):
        left, right = a.get(k, {}), b.get(k, {})
        if left.get("state", "disabled") == right.get("state", "disabled") == "disabled":
            continue
        if ("disabled" in (left.get("state", "disabled"), right.get("state", "disabled"))
                or any(not same_field(f, left.get(f), right.get(f)) for f in ("version", "kind"))):
            changed_inputs.append(k)
    stats = ha["hook_stats"] and hb["hook_stats"]
    changes = []
    for k in sorted(selected):
        delta = module_delta(a.get(k, {}), b.get(k, {}), stats)
        if delta:
            changes.append(dict(id=k, changes=delta))
    events_a, events_b = event_counts(first_report["events"]), event_counts(second_report["events"])
    events = [dict(event=dict(key), count_a=events_a[key], count_b=events_b[key])
              for key in sorted(events_a.keys() | events_b.keys(), key=repr) if events_a[key] != events_b[key]]
    return dict(mode="compare-orders", a=first_report, b=second_report,
                blocks=first_report["blocks"] + second_report["blocks"],
                order_a=order_a, order_b=order_b, reversed_pairs=reversed_pairs,
                comparable=bool(reversed_pairs and not host_changes and not changed_inputs),
                host_changes=host_changes, changed_inputs=changed_inputs, stats_compared=stats,
                modules=changes, events=events)
