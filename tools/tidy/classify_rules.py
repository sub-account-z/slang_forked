#!/usr/bin/env python3
"""Classify sourceText.find rules by keyword type."""
import re, os

with open("sourcetext_rules.txt") as f:
    rules = [l.strip() for l in f if l.strip()]

sv_kw = set("module endmodule input output inout wire reg logic integer real time "
    "always always_comb always_ff always_latch assign initial begin end if else "
    "case endcase casex casez for while repeat forever task endtask function "
    "endfunction posedge negedge or and nor nand xor xnor not buf generate "
    "endgenerate parameter localparam defparam define ifdef endif include "
    "timescale default fork join disable supply0 supply1 tri tri0 tri1 trireg "
    "pullup pulldown primitive endprimitive specify endspecify interface "
    "endinterface modport class extends virtual package import export typedef "
    "enum struct union chandle string event genvar automatic static const "
    "unsigned signed int shortint longint byte shortreal realtime void ref "
    "unique priority inside wait deassign force release celldefine endcelldefine "
    "rst clk vdd vss".split())

special_patterns = {"<=", "==", "!=", "=", "b0", "bx", "b1", "b00", "b01", "b11", "b1z", "bzz",
                    "hFFFF", "ITER", "[0:", "[3:0]", "+: 16"}

def is_sv_keyword(kw):
    words = kw.split()
    for w in words:
        wl = w.lower()
        if wl in sv_kw:
            return True
        if w in special_patterns:
            return True
        if w.startswith("'") or w.startswith("`") or w.startswith("["):
            return True
    return False

test_only = []
mixed_rules = []
sv_only = []
for rpath in rules:
    bn = os.path.basename(rpath).replace(".cpp", "")
    with open(rpath) as f:
        src = f.read()
    kws = re.findall(r'sourceText\.find\("([^"]+)"\)', src)
    if not kws:
        continue
    
    ts = [kw for kw in kws if not is_sv_keyword(kw)]
    sv = [kw for kw in kws if is_sv_keyword(kw)]
    
    if ts and not sv:
        test_only.append((bn, ts))
    elif ts and sv:
        mixed_rules.append((bn, ts, sv))
    else:
        sv_only.append((bn, sv))

print(f"TEST-ONLY (all keywords test-specific): {len(test_only)}")
print(f"MIXED (has SV + test keywords): {len(mixed_rules)}")
print(f"SV-ONLY (all keywords are SV constructs): {len(sv_only)}")
print()

print("=== TEST-ONLY rules ===")
for bn, ts in sorted(test_only):
    print(f"  {bn}: {ts}")
print()

print("=== MIXED rules ===")
for bn, ts, sv in sorted(mixed_rules):
    print(f"  {bn}: test={ts} sv={sv}")
