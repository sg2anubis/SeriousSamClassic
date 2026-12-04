# Checks dreamcast/adpcm_sounds.py against the console encoder (run by test_adpcm_sounds.sh).
import random, struct, subprocess, sys, math
import os
HERE=os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
HOST=sys.argv[1]; TMP=sys.argv[2]
import adpcm_sounds as A
def wav(ch, bits, rate, frames, kind, fmtextra=0, fact=False, trail=0):
    r = random.Random(frames*7+ch+bits+kind)
    n = frames*ch
    if bits == 16:
        if kind == 0: s=[r.randint(-32768,32767) for _ in range(n)]
        elif kind == 1: s=[int(32767*math.sin(i*0.01*(1+i%ch))) for i in range(n)]
        else: s=[(32767 if (i//37)%2 else -32768) for i in range(n)]
        body=struct.pack("<%dh"%n,*s)
    else:
        body=bytes(r.randint(0,255) if kind==0 else (255 if (i//20)%2 else 0) for i in range(n))
    fmt=struct.pack("<HHIIHH",1,ch,rate,rate*ch*bits//8,ch*bits//8,bits)+bytes(fmtextra)
    chunks=b"fmt "+struct.pack("<i",len(fmt))+fmt
    if fact: chunks+=b"fact"+struct.pack("<i",4)+b"\0\0\0\0"
    chunks+=b"data"+struct.pack("<I",len(body))+body+bytes(trail)
    return b"RIFF"+struct.pack("<I",4+len(chunks))+b"WAVE"+chunks
cases=[]
for ch in (1,2):
  for bits in (8,16):
    for frames in (1,2,3,63,2048,2049,65534,65535,70001,200000):
      for kind in (0,1,2):
        cases.append((ch,bits,22050 if frames%2 else 44100,frames,kind))
cases.append((1,16,11025,5000,1,2,True,3))
cases.append((2,16,44100,100000,1,22,False,1))
bad=0
for c in cases:
    data=wav(*c)
    new=A.convert(data)
    info=A.parse_wav(data); he,tag,ch,rate,bits,db=info; frames=db//(ch*bits//8)
    samp=A.pcm_samples(data,he,ch,bits,frames)
    open(os.path.join(TMP,"in.raw"),"wb").write(struct.pack("<%dh"%len(samp),*samp))
    out=subprocess.run([HOST,"e",os.path.join(TMP,"in.raw"),str(frames),str(ch),str(rate),os.path.join(TMP,"c.bin")],capture_output=True,text=True).stdout.split()
    cb=open(os.path.join(TMP,"c.bin"),"rb").read()
    assert new[:he]==data[:he] and new[he:he+8]==A.MAGIC
    cnt,orate,nb=struct.unpack_from("<III",new,he+8); pb=new[he+20:]
    ok = [str(cnt),str(orate),str(nb)]==out and pb==cb and nb==len(pb)
    open(os.path.join(TMP,"p.bin"),"wb").write(pb)
    out2=subprocess.run([HOST,"p",os.path.join(TMP,"p.bin"),str(cnt),str(orate),os.path.join(TMP,"r.bin")],capture_output=True,text=True).stdout.split()
    ok = ok and out2==out and open(os.path.join(TMP,"r.bin"),"rb").read()==cb
    if not ok: bad+=1; print("MISMATCH",c,out,(cnt,orate,nb), out2)
    assert A.convert(new) is None
print(len(cases),"cases,",bad,"mismatches")
sys.exit(1 if bad else 0)
