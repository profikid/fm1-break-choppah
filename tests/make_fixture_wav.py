#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Generate deterministic synthetic drum loops for tests; no sampled breaks are used or redistributed."""
import argparse, math, struct, wave
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument("output"); p.add_argument("--bpm",type=float,default=120.0); p.add_argument("--bars",type=int,default=4); p.add_argument("--rate",type=int,default=22050)
a=p.parse_args()
if a.bpm<=0 or a.bars<1: p.error("BPM and bars must be positive")
n=round(a.rate*240.0*a.bars/a.bpm); x=[0.0]*n
def hit(at,length,fn):
    for i in range(at,min(n,at+length)): x[i]+=fn(i-at)
beat=60.0/a.bpm
for b in range(a.bars*4):
    at=round(b*beat*a.rate)
    if b%4 in (0,2): hit(at,round(.18*a.rate),lambda j:.82*math.exp(-j/(a.rate*.035))*math.sin(2*math.pi*(58+35*math.exp(-j/(a.rate*.02)))*j/a.rate))
    if b%4 in (1,3): hit(at,round(.12*a.rate),lambda j:.48*math.exp(-j/(a.rate*.025))*(math.sin(2*math.pi*185*j/a.rate)+.35*math.sin(2*math.pi*740*j/a.rate)))
    for eighth in (0,1):
        h=at+round(eighth*beat*.5*a.rate)
        hit(h,round(.025*a.rate),lambda j:.12*math.exp(-j/(a.rate*.004))*(1 if (j//3)%2 else -1))
for b in range(1,a.bars,2):
    at=round((b*4+3.5)*beat*a.rate)
    hit(at,round(.12*a.rate),lambda j:.22*math.exp(-j/(a.rate*.025))*math.sin(2*math.pi*72*j/a.rate))
peak=max(1.0,max(abs(v) for v in x))
Path(a.output).parent.mkdir(parents=True,exist_ok=True)
with wave.open(a.output,"wb") as w:
    w.setnchannels(1); w.setsampwidth(4); w.setframerate(a.rate)
    w.writeframes(b"".join(struct.pack("<f",v/peak) for v in x))
