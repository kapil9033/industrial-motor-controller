"""Offline-only protocol codec. No transport or device access."""
import json
import pathlib
import struct
import zlib

SPEC = json.loads(pathlib.Path(__file__).with_name("protocol.json").read_text())

def _pack(layout, values):
    data = struct.pack(layout["format"], *(values[k] for k in layout["fields"]))
    return data + struct.pack("<I", zlib.crc32(data))

def _unpack(data, layout, version, kind):
    if len(data) != layout["size"]:
        raise ValueError("BadLength")
    if data[:4] != b"IM" + bytes((version, kind)):
        raise ValueError("BadHeader")
    if zlib.crc32(data[:-4]) != struct.unpack("<I", data[-4:])[0]:
        raise ValueError("BadChecksum")
    return dict(zip(layout["fields"], struct.unpack(layout["format"], data[:-4])))

def _command_valid(c):
    return (all(c[k] > 0 for k in ("motor","controller","channel","source","epoch","sequence"))
            and c["enable"] in (0,1) and 0 <= c["duty_permille"] <= 1000
            and (c["enable"] or c["duty_permille"] == 0))

def encode_command(version, **fields):
    if version not in (1,2):
        raise ValueError("BadHeader")
    c = dict(fields, magic=b"IM", version=version, type=1)
    if not _command_valid(c):
        raise ValueError("BadField")
    return _pack(SPEC["command"], c)

def decode_command(data, version):
    if version not in (1,2):
        raise ValueError("BadHeader")
    c = _unpack(data, SPEC["command"], version, 1)
    if not _command_valid(c):
        raise ValueError("BadField")
    return c

def decode_reply(data, version):
    if version not in (1,2):
        raise ValueError("BadHeader")
    r = _unpack(data, SPEC["reply_v"+str(version)], version, 2)
    w, s, f = r["wire"], r["scheduler"], r["flags"]
    confirmed, stopped = bool(f & 1), bool(f & 2)
    if w > 4 or (s > 13 and s != 255) or f > 3 or r["reserved"]:
        raise ValueError("BadField")
    if ((w == 0 and (not r["motor"] or not r["sequence"] or s == 255))
        or (w != 0 and (r["motor"] or r["sequence"] or s != 255 or confirmed))
        or (confirmed and (s != 0 or stopped))):
        raise ValueError("BadField")
    if version == 2:
        ids = [r[k] for k in ("controller","channel","source","epoch")]
        diag = [r[k] for k in ("reason","apply","disable","inhibit")]
        if (w == 0 and not all(ids)) or (w != 0 and (any(ids) or diag != [255]*4)):
            raise ValueError("BadField")
        if any(v > limit and v != 255 for v,limit in zip(diag,(8,5,5,5))):
            raise ValueError("BadField")
        if confirmed and diag != [0,0,255,0]:
            raise ValueError("BadField")
    r["confirmed"], r["stopped"] = confirmed, stopped
    del r["magic"]
    return r
