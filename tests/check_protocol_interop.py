import pathlib
import subprocess
import sys
import unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"pc_tools"))
from protocol_codec import encode_command, decode_command, decode_reply

def main():
    lines=subprocess.check_output([sys.argv[1]],text=True).splitlines()
    if len(lines)!=4:
        raise RuntimeError("Unexpected fixture count")
    frames=[bytes.fromhex(line) for line in lines]
    fields=dict(motor=1,controller=2,channel=3,source=0x1234,epoch=0x0102030405060708,
                sequence=0x1112131415161718,issued=0x2122232425262728,enable=1,duty_permille=400)
    for version in (1,2):
        if encode_command(version,**fields)!=frames[version-1]:
            raise RuntimeError("Cross-language command mismatch")
        if decode_command(frames[version-1],version)["sequence"]!=fields["sequence"]:
            raise RuntimeError("Command decode mismatch")
        r=decode_reply(frames[version+1],version)
        if not r["confirmed"] or r["sequence"]!=fields["sequence"]:
            raise RuntimeError("Reply mismatch")
        if version==2 and (r["epoch"]!=fields["epoch"] or r["source"]!=fields["source"]):
            raise RuntimeError("Session mismatch")
        bad=bytearray(frames[version+1]);bad[8]^=1
        try:
            decode_reply(bad,version)
        except ValueError as exc:
            if str(exc)!="BadChecksum":
                raise
        else:
            raise RuntimeError("Corruption accepted")
    print("CROSS_LANGUAGE_PASS")
if __name__=="__main__":
    main()
