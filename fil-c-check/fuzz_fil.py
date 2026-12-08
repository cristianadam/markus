#!/usr/bin/env python3
"""Dumb mutation fuzzer for the Fil-C-built markus fuzz harness.

libFuzzer/AFL instrumentation does not compose with Fil-C's runtime, so this
drives the standalone replay driver (fuzz_markus_standalone) with random
mutations of the seed corpus. Any Fil-C memory-safety panic shows up as a
non-zero exit or a signal; the offending input is saved to ./crashes/.

Usage: fuzz_fil.py <harness-binary> <corpus-dir> [seconds]
"""
import os
import random
import subprocess
import sys
import time

harness, corpus_dir = sys.argv[1], sys.argv[2]
seconds = float(sys.argv[3]) if len(sys.argv) > 3 else 60.0
crash_dir = os.path.join(os.path.dirname(os.path.abspath(harness)), "crashes")
os.makedirs(crash_dir, exist_ok=True)

seeds = []
for name in sorted(os.listdir(corpus_dir)):
    path = os.path.join(corpus_dir, name)
    if os.path.isfile(path):
        with open(path, "rb") as f:
            seeds.append(f.read())
if not seeds:
    sys.exit("no seed files")

# Markdown-ish tokens to splice in, to reach parser paths the seeds lack.
TOKENS = [b"|", b"---", b"```", b"~~", b"$", b"[", b"]", b"(", b")", b"<", b">",
          b"&", b"!", b"#", b"*", b"_", b"`", b"\n", b"\n\n", b"    ", b"\t",
          b"<details>", b"</details>", b"[^1]", b"<script>", b"$$", b"\\"]

def mutate(data: bytes) -> bytes:
    b = bytearray(data)
    for _ in range(random.randint(1, 6)):
        if not b:
            b = bytearray(seeds[random.randrange(len(seeds))])
        op = random.randrange(8)
        i = random.randrange(len(b))
        if op == 0:  # bit flip
            b[i] ^= 1 << random.randrange(8)
        elif op == 1:  # byte replace
            b[i] = random.randrange(256)
        elif op == 2:  # delete a slice
            j = min(len(b), i + random.randrange(1, 64))
            del b[i:j]
        elif op == 3:  # insert random token
            b[i:i] = random.choice(TOKENS)
        elif op == 4:  # truncate
            del b[i:]
        elif op == 5:  # duplicate a slice
            j = min(len(b), i + random.randrange(1, 256))
            b[i:i] = b[i:j]
        elif op == 6:  # splice in another seed's slice
            other = seeds[random.randrange(len(seeds))]
            j = random.randrange(len(other))
            k = min(len(other), j + random.randrange(1, 256))
            b[i:i] = other[j:k]
        else:  # append token
            b += random.choice(TOKENS)
    return bytes(b[:70000])

start = time.time()
runs = 0
crashes = 0
while time.time() - start < seconds:
    unit = mutate(seeds[random.randrange(len(seeds))])
    path = "/tmp/fuzz_unit"
    with open(path, "wb") as f:
        f.write(unit)
    try:
        rc = subprocess.run([harness, path], timeout=30).returncode
    except subprocess.TimeoutExpired:
        rc = "timeout"
    runs += 1
    if rc != 0:
        crashes += 1
        name = os.path.join(crash_dir, f"crash_{int(time.time()*1000)}_{runs}")
        with open(name, "wb") as f:
            f.write(unit)
        print(f"CRASH rc={rc} after {runs} runs, saved {name}", flush=True)

print(f"done: {runs} runs in {time.time()-start:.0f}s, {crashes} crashes", flush=True)