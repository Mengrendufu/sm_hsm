#!/usr/bin/env bash
set -eu

EXAMPLES_DIR=$(cd "$(dirname "$0")" && pwd)
REPO_DIR=$(cd "$EXAMPLES_DIR/.." && pwd)
SEMTRACE_DIR=$(cd "$REPO_DIR/../sm_semtrace" && pwd)

BIN="$EXAMPLES_DIR/sm_hsm_smhsmtst_trace"
TRACE_BIN="${1:-$EXAMPLES_DIR/sm_trace.bin}"
LOG_FILE="$EXAMPLES_DIR/smhsmtst.log"

cc -std=c99 -Wall -Wextra -pthread \
    -I"$REPO_DIR/include" \
    -I"$EXAMPLES_DIR/application" \
    -I"$EXAMPLES_DIR/bsp" \
    -I"$EXAMPLES_DIR/ports" \
    -I"$SEMTRACE_DIR/include" \
    -I"$SEMTRACE_DIR/sm_hdlc/include" \
    -I"$SEMTRACE_DIR/sm_hdlc/ports" \
    "$REPO_DIR/src/sm_hsm.c" \
    "$EXAMPLES_DIR/application/smhsmtst.c" \
    "$EXAMPLES_DIR/application/main.c" \
    "$EXAMPLES_DIR/bsp/bsp.c" \
    "$EXAMPLES_DIR/ports/sm_port.c" \
    "$SEMTRACE_DIR/src/sm_semtrace.c" \
    "$SEMTRACE_DIR/sm_hdlc/src/hdlc_encoder.c" \
    "$SEMTRACE_DIR/sm_hdlc/src/hdlc_framing.c" \
    -o "$BIN"

READY_FILE="$EXAMPLES_DIR/.udp_ready"
rm -f "$READY_FILE" "$TRACE_BIN"
RECV_PID=
cleanup() {
    if [ -n "$RECV_PID" ]; then
        kill "$RECV_PID" 2>/dev/null || true
    fi
    rm -f "$READY_FILE"
}
trap cleanup EXIT

python3 - "$TRACE_BIN" "$READY_FILE" <<'PY' &
import socket
import sys

trace_path = sys.argv[1]
ready_path = sys.argv[2]

s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.bind(("127.0.0.1", 55000))
with open(ready_path, "w") as f:
    f.write("1")
s.settimeout(0.5)
with open(trace_path, "wb") as out:
    while True:
        try:
            data, _ = s.recvfrom(2048)
        except socket.timeout:
            break
        out.write(data)
s.close()
PY
RECV_PID=$!

for _ in $(seq 1 100); do
    if [ -f "$READY_FILE" ]; then
        break
    fi
    sleep 0.02
done

"$BIN" > /dev/null 2> "$LOG_FILE"
wait "$RECV_PID"
RECV_PID=
rm -f "$READY_FILE"
trap - EXIT

echo "trace: $TRACE_BIN"
echo "log:   $LOG_FILE"
echo "---- decoded trace (first 40 frames) ----"
python3 - "$TRACE_BIN" <<'PY'
import sys
from collections import Counter

REC_NAMES = {
    0x10: "REG_OBJ",
    0x11: "REG_STATE",
    0x12: "REG_SIG",
    0x13: "INIT",
    0x14: "ENTRY",
    0x15: "EXIT",
    0x16: "TRAN",
    0x17: "EVT_PROCESS",
    0x18: "TOP_INIT",
}

data = open(sys.argv[1], "rb").read()
frames = []
i = 0
n = len(data)
while i < n:
    if data[i] != 0x7E:
        i += 1
        continue
    j = i + 1
    raw = bytearray()
    while j < n and data[j] != 0x7E:
        b = data[j]
        if b == 0x7D:
            j += 1
            if j >= n:
                break
            raw.append(data[j] ^ 0x20)
        else:
            raw.append(b)
        j += 1
    if j < n and len(raw) >= 4:
        frames.append(bytes(raw))
    i = j + 1

good = []
bad = 0
for raw in frames:
    if len(raw) != 3 + raw[2] + 1:
        bad += 1
        continue
    if ((sum(raw[:-1]) + raw[-1]) & 0xFF) != 0xFF:
        bad += 1
        continue
    good.append(raw)

def u32(b):
    return int.from_bytes(b, "big")

def u16(b):
    return int.from_bytes(b, "big")

objs = {}
states = {}
sigs = {}
for raw in good:
    rec = raw[1]
    pl = raw[3:-1]
    if rec == 0x10:
        objs[u32(pl[:4])] = pl[4:].decode("ascii", "replace")
    elif rec == 0x11:
        states[u32(pl[:4])] = pl[4:].decode("ascii", "replace")
    elif rec == 0x12:
        sigs[(u32(pl[:4]), u16(pl[4:6]))] = pl[6:].decode("ascii", "replace")

def oname(tok):
    return objs.get(tok, "0x%08X" % tok)

def sname(tok):
    return "TOP" if tok == 0 else states.get(tok, "0x%08X" % tok)

def signame(obj, sig):
    return sigs.get((obj, sig), "0x%04X" % sig)

def fmt(seq, name, fields):
    parts = [("[%3u]" % seq).replace(" ", "="), name.ljust(12, "=")]
    parts.extend(f.ljust(24, "=") for f in fields)
    return "====" + "====".join(parts) + "===="

def describe(raw):
    seq, rec, ln = raw[0], raw[1], raw[2]
    pl = raw[3:-1]
    name = REC_NAMES.get(rec, "REC_%02X" % rec)
    if rec == 0x10:
        tok = u32(pl[:4])
        return fmt(seq, name, [
            "obj=%s" % oname(tok),
            "name=%s" % pl[4:].decode("ascii", "replace")])
    if rec == 0x11:
        tok = u32(pl[:4])
        return fmt(seq, name, [
            "state=%s" % sname(tok),
            "name=%s" % pl[4:].decode("ascii", "replace")])
    if rec == 0x12:
        tok = u32(pl[:4])
        sig = u16(pl[4:6])
        return fmt(seq, name, [
            "obj=%s" % oname(tok),
            "sig=0x%04X" % sig,
            "name=%s" % pl[6:].decode("ascii", "replace")])
    if rec == 0x18:
        tok = u32(pl[:4])
        tgt = u32(pl[4:8])
        return fmt(seq, name, [
            "obj=%s" % oname(tok),
            "target=%s" % sname(tgt)])
    if rec == 0x13:
        tok = u32(pl[:4])
        src = u32(pl[4:8])
        tgt = u32(pl[8:12])
        return fmt(seq, name, [
            "obj=%s" % oname(tok),
            "source=%s" % sname(src),
            "target=%s" % sname(tgt)])
    if rec in (0x14, 0x15):
        tok = u32(pl[:4])
        st = u32(pl[4:8])
        return fmt(seq, name, [
            "obj=%s" % oname(tok),
            "state=%s" % sname(st)])
    if rec == 0x16:
        tok = u32(pl[:4])
        src = u32(pl[4:8])
        tgt = u32(pl[8:12])
        return fmt(seq, name, [
            "obj=%s" % oname(tok),
            "source=%s" % sname(src),
            "target=%s" % sname(tgt)])
    if rec == 0x17 and len(pl) >= 11:
        tok = u32(pl[:4])
        sig = u16(pl[4:6])
        state = u32(pl[6:10])
        result = pl[10]
        result_names = {0: "HANDLED", 1: "TRAN", 2: "SUPER",
                        3: "HIST", 4: "UNHANDLED"}
        return fmt(seq, name, [
            "obj=%s" % oname(tok),
            "sig=%s" % signame(tok, sig),
            "state=%s" % sname(state),
            "result=%s" % result_names.get(result, "0x%02X" % result)])
    if rec == 0x17:
        tok = u32(pl[:4])
        sig = u16(pl[4:6])
        return fmt(seq, name, [
            "obj=%s" % oname(tok),
            "sig=%s" % signame(tok, sig)])
    return fmt(seq, name, [
        "len=%u" % ln,
        "payload=%s" % pl.hex()])

print("frames=%u bad=%u bytes=%u" % (len(good), bad, len(data)))
counts = Counter(raw[1] for raw in good)
print("counts:", " ".join(
    "%s=%u" % (REC_NAMES.get(k, "0x%02X" % k), counts[k])
    for k in sorted(counts)))
for raw in good[:40]:
    print(describe(raw))
if len(good) > 40:
    print("... %u more frames in %s" % (len(good) - 40, sys.argv[1]))
PY
