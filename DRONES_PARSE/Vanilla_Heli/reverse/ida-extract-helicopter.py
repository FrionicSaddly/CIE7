# IDA Python Script — Helicopter engine binding extractor for Arma Reforger.
# Drop in C:\tools\ next to ida-extract-offsets.py and run:
#   File → Script File → ida-extract-helicopter.py
#
# Produces  C:\tools\extracted-helicopter.json  with:
#   * vftable EA/RVA for every helicopter class
#   * ctor/dtor EAs and offset writes (so we can map native struct layouts)
#   * For each proto external method name string -> closest function pointer
#     in the same registrar block (i.e. the native impl)
#
# Pre-discovered RTTI / string anchors (RVA, image base 0x140000000):
#   0x190FD30  RotorCount
#   0x190FD40  RotorSetForceScaleState
#   ...        (full list under METHOD_STRINGS)
#
# These let the script skip the substring search and jump straight to refs.

import idautils
import idaapi
import idc
import ida_bytes
import ida_funcs
import ida_hexrays
import ida_name
import ida_xref
import ida_segment
import json
import re
import os
import time

OUTPUT_PATH = r"C:\tools\extracted-helicopter.json"
IMAGE_BASE  = 0x140000000

# C++ classes we care about (substring match on demangled names)
INTERESTING_CLASSES = [
    "gamecode::VehicleHelicopterSimulation",
    "gamecode::VehicleHelicopterSimulationClass",
    "gamecode::VehicleHelicopterSimulationPrefabData",
    "gamecode::_VehicleHelicopterSimulation_Layout",
    "gamecode::HelicopterControllerComponent",
    "gamecode::HelicopterControllerComponentClass",
    "gamecode::HelicopterControllerComponentSerializer",
    "gamecode::HelicopterControllerComponentPrefabData",
    "gamecode::HelicopterControllerInputs",
    "gamecode::HelicopterAutopilotHelperComponent",
    "gamecode::HelicopterAutopilotHelperComponentClass",
    "gamecode::NwkHeliMovementComponent",
    "gamecode::NwkHeliMovementComponentClass",
    "gamecode::_NwkHeliMovementComponent_Layout",
    "gamecode::HelipadComponent",
    "gamecode::HelipadComponentClass",
    "gamecode::HelipadComponentPrefabData",
    "gamecode::HelicopterRotorConfig",
    "gamecode::VehiclePartRotor",
    "vhc::gamecode::Helicopter",
    "vhc::gamecode::HelicopterEngine",
    "vhc::gamecode::HelicopterHull",
    "vhc::gamecode::HelicopterRotor",
    "vhc::gamecode::HelicopterRotorMain",
    "vhc::gamecode::HelicopterRotorTail",
    "vhc::gamecode::RotorPosition",
    "ailib::AIHelicopterMovementComponent",
    "ailib::AIHelicopterMovementComponentClass",
]

# Anchor strings found by sysinternals-like scan of ArmaReforgerSteam.exe.
# Each entry is (RVA, "name", "owning_class"). The script walks xrefs to
# that EA and reports the function call sites — usually the registrar body
# that pushes (name, &native_impl) into a binding table.
METHOD_STRINGS = [
    # VehicleHelicopterSimulation proto external
    (0x190FD30, "RotorCount",              "VehicleHelicopterSimulation"),
    (0x190FD40, "RotorSetForceScaleState", "VehicleHelicopterSimulation"),
    (0x190FD58, "RotorSetTorqueScaleState","VehicleHelicopterSimulation"),
    (0x190FD78, "RotorGetTransform",       "VehicleHelicopterSimulation"),
    (0x190FD90, "RotorGetAxis",            "VehicleHelicopterSimulation"),
    (0x190FDA0, "RotorGetRadius",          "VehicleHelicopterSimulation"),
    (0x190FDB0, "RotorGetSpinDirection",   "VehicleHelicopterSimulation"),
    (0x190FDC8, "RotorGetRPMTarget",       "VehicleHelicopterSimulation"),
    (0x190FDE0, "RotorGetRPM",             "VehicleHelicopterSimulation"),
    (0x190FDF0, "RotorGetState",           "VehicleHelicopterSimulation"),

    # HelicopterControllerComponent proto external
    (0x1917EC8, "GetCollectiveMode",       "HelicopterControllerComponent"),
    (0x1917EE0, "SetCollectiveMode",       "HelicopterControllerComponent"),
    (0x1917EF8, "GetCollectiveInputType",  "HelicopterControllerComponent"),
    (0x1917F50, "GetAutohoverEnabled",     "HelicopterControllerComponent"),
    (0x1917F68, "SetAutohoverEnabled",     "HelicopterControllerComponent"),

    # NwkHeliMovementComponent
    (0x19405A8, "Rpc_USendMove_S",         "NwkHeliMovementComponent"),
]


def safe_decompile(func_ea):
    try:
        cfunc = ida_hexrays.decompile(func_ea)
        if cfunc is None:
            return None
        return str(cfunc)
    except Exception:
        return None


def extract_offsets_from_text(text):
    """Same regex extractor as the master script."""
    found = []
    if not text:
        return found
    p1 = re.compile(
        r"\*\(_(?P<sz>QWORD|DWORD|WORD|BYTE)\s*\*\)\("
        r"(?P<base>\w+)\s*\+\s*(?P<off>0x[0-9A-Fa-f]+|\d+)\)\s*=",
        re.MULTILINE,
    )
    for m in p1.finditer(text):
        off = int(m.group("off"), 0)
        found.append({
            "offset": off,
            "size": m.group("sz"),
            "base": m.group("base"),
            "kind": "ptr_cast",
            "raw": m.group(0),
        })
    p2 = re.compile(
        r"(?<![a-zA-Z0-9_\)])(?P<base>[a-zA-Z_]\w*)\["
        r"(?P<idx>\d+)\]\s*=", re.MULTILINE)
    for m in p2.finditer(text):
        base = m.group("base")
        if base in ("a1","a2","this","v1","v2","v3","v4","v5","v6",
                    "v7","v8","v9","v10","result"):
            off = int(m.group("idx")) * 8
            found.append({
                "offset": off,
                "size": "QWORD",
                "base": base,
                "kind": "qword_array",
                "raw": m.group(0),
            })
    p3 = re.compile(r"(?P<base>this|a1)->(?P<field>\w+)\s*=", re.MULTILINE)
    for m in p3.finditer(text):
        found.append({
            "offset": None,
            "field": m.group("field"),
            "base": m.group("base"),
            "kind": "named_field",
            "raw": m.group(0),
        })
    return found


def find_function_containing(ea):
    func = ida_funcs.get_func(ea)
    return func.start_ea if func else None


def xrefs_to(ea):
    return [x.frm for x in idautils.XrefsTo(ea, 0)]


def stage_vtables(results):
    """Stage A — vtable scan via mangled ??_7 prefix (same as master script)."""
    SHORT = 0
    try:
        SHORT = idc.get_inf_attr(idc.INF_SHORT_DEMNAMES)
    except Exception:
        try:
            SHORT = idc.get_inf_attr(idc.INF_SHORT_DN)
        except Exception:
            SHORT = 0

    all_vtables = {}
    for ea, mangled in idautils.Names():
        if not mangled or not mangled.startswith("??_7"):
            continue
        d = None
        try: d = idc.demangle_name(mangled, SHORT)
        except Exception: pass
        if not d:
            try: d = ida_name.demangle_name(mangled, 0)
            except Exception: pass
        if not d: d = mangled
        cls = d.replace("const ", "").strip().replace("::`vftable'", "").replace("::vftable", "")
        all_vtables.setdefault(cls, []).append(ea)
    print(f"[Stage A] Discovered {len(all_vtables)} unique classes via vtable scan.")

    for cls_key in INTERESTING_CLASSES:
        short = cls_key.split("::")[-1]
        matched = {n: eas for n, eas in all_vtables.items() if short in n}
        if not matched:
            results[cls_key] = {"found": False}
            continue
        best = cls_key if cls_key in matched else None
        if best is None:
            for n in matched:
                if n.endswith("::" + short) or n == short:
                    best = n; break
            if best is None:
                best = sorted(matched.keys(), key=len)[0]
        vt_eas = matched[best]
        results[cls_key] = {
            "found": True,
            "matched_name": best,
            "all_matches": list(matched.keys()),
            "vtables": [{"ea": hex(e), "rva": hex(e - IMAGE_BASE)} for e in vt_eas],
            "constructors": [],
        }
        # ctors via first vtable xrefs (cap 6 per class)
        for x_ea in xrefs_to(vt_eas[0])[:6]:
            fs = find_function_containing(x_ea)
            if not fs: continue
            if any(c["ea"] == hex(fs) for c in results[cls_key]["constructors"]):
                continue
            text = safe_decompile(fs)
            if not text: continue
            offs = extract_offsets_from_text(text)
            results[cls_key]["constructors"].append({
                "ea": hex(fs), "rva": hex(fs - IMAGE_BASE),
                "decompile_first_30_lines": "\n".join(text.split("\n")[:30]),
                "offsets": offs,
            })
        print(f"  [+] {cls_key}: vtables={len(vt_eas)}, ctors={len(results[cls_key]['constructors'])}")


def stage_method_bindings(results):
    """Stage B — for each known method string, find xrefs to the string and
    record nearby function-pointer candidates by walking the function that
    referenced it (typically a *Registrator constructor)."""
    bindings = []
    for rva, name, owner_class in METHOD_STRINGS:
        str_ea = IMAGE_BASE + rva
        refs = xrefs_to(str_ea)
        for r_ea in refs:
            f_start = find_function_containing(r_ea)
            if not f_start:
                continue
            text = safe_decompile(f_start)
            if not text:
                bindings.append({
                    "name": name,
                    "owner": owner_class,
                    "string_rva": hex(rva),
                    "xref_in_func_ea": hex(f_start),
                    "xref_in_func_rva": hex(f_start - IMAGE_BASE),
                    "decompile": None,
                })
                continue
            # Grab a window of 6 lines around the line that mentions the name.
            lines = text.split("\n")
            window = []
            for i, line in enumerate(lines):
                if name in line:
                    lo = max(0, i - 2); hi = min(len(lines), i + 5)
                    window = lines[lo:hi]
                    break
            bindings.append({
                "name": name,
                "owner": owner_class,
                "string_rva": hex(rva),
                "xref_in_func_ea": hex(f_start),
                "xref_in_func_rva": hex(f_start - IMAGE_BASE),
                "registrar_window": "\n".join(window) if window else None,
            })
    results["_method_bindings"] = bindings
    print(f"[Stage B] Method bindings recorded: {len(bindings)}")


def main():
    print("=" * 60)
    print("Helicopter Engine Binding Extractor")
    print("=" * 60)
    if not ida_hexrays.init_hexrays_plugin():
        print("[!] Hex-Rays unavailable, aborting.")
        return
    results = {}
    print("\n[Stage A] vtable / ctor scan")
    stage_vtables(results)
    print("\n[Stage B] proto external method binding scan")
    stage_method_bindings(results)

    os.makedirs(os.path.dirname(OUTPUT_PATH), exist_ok=True)
    with open(OUTPUT_PATH, "w", encoding="utf-8") as f:
        json.dump(results, f, indent=2, ensure_ascii=False)
    print(f"\n[+] Wrote {OUTPUT_PATH}")
    found = sum(1 for k, v in results.items() if isinstance(v, dict) and v.get("found"))
    bcount = len(results.get("_method_bindings", []))
    print(f"[+] Summary: {found} classes resolved, {bcount} method bindings recorded.")


if __name__ == "__main__":
    main()
