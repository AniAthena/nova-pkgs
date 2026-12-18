#!/usr/bin/env python3
# fetch.py CACHE HASH DEST: download the NAR the cache's narinfo for HASH
# names and unpack it to DEST.
import io, os, sys, urllib.request
import zstandard

cache, hash_, dest = sys.argv[1:4]


def get(url):
    request = urllib.request.Request(url, headers={"User-Agent": "nar-fetch/1"})
    return urllib.request.urlopen(request).read()


narinfo = get(f"{cache}/{hash_}.narinfo").decode()
fields = dict(line.split(": ", 1) for line in narinfo.splitlines() if ": " in line)
data = get(f"{cache}/{fields['URL']}")
if fields.get("Compression") == "zstd":
    data = zstandard.ZstdDecompressor().stream_reader(io.BytesIO(data)).read()
stream = io.BytesIO(data)


def read_int():
    return int.from_bytes(stream.read(8), "little")


def read_str():
    n = read_int()
    s = stream.read(n)
    stream.read((8 - n % 8) % 8)
    return s


def expect(s):
    got = read_str()
    if got != s:
        sys.exit(f"NAR: expected {s!r}, got {got!r}")


def node(path):
    expect(b"(")
    expect(b"type")
    kind = read_str()
    if kind == b"regular":
        tag = read_str()
        if tag == b"executable":
            expect(b"")
            tag = read_str()
        assert tag == b"contents"
        with open(path, "wb") as f:
            f.write(read_str())
        expect(b")")
    elif kind == b"directory":
        os.makedirs(path, exist_ok=True)
        while True:
            tag = read_str()
            if tag == b")":
                break
            assert tag == b"entry"
            expect(b"(")
            expect(b"name")
            name = read_str().decode()
            expect(b"node")
            node(os.path.join(path, name))
            expect(b")")
    elif kind == b"symlink":
        expect(b"target")
        target = read_str().decode()
        expect(b")")
        print(f"symlink {path} -> {target} (skipped)")
    else:
        sys.exit(f"NAR: type {kind!r}")


expect(b"nix-archive-1")
node(dest)
print(f"{fields['StorePath']} -> {dest}")
