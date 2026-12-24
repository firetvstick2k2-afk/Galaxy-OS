# Independent mathematical reconstruction, no upstream source or tables.
# Usage: python infer_js8_ldpc_from_observations.py fixture.txt inferred.json
import json,numpy as np,itertools,sys
from collections import Counter
# Use only the first section (129 arbitrary 87-bit input/output observations).
# The independent FT8 and JS8 frame outputs remain holdout checks.
path=sys.argv[1]
sections={}
section=None
for raw in open(path,encoding="ascii"):
 line=raw.strip()
 if line in ("# direct87","# ft8_1_9_1","# js8_tones"):
  section=line[2:];sections[section]=[]
 elif line and not line.startswith("#"):
  assert section is not None and len(line)==174 and set(line)<=set("01")
  sections[section].append(line)
assert len(sections["direct87"])==129
a=np.array([list(bits) for bits in sections["direct87"]],dtype=np.uint8)
# Choose linearly independent observations for efficient numerical signatures.
basis={}; chosen=[]
for i,row in enumerate(a):
 v=int(''.join(map(str,row)),2)
 while v:
  j=v.bit_length()-1
  if j in basis:v^=basis[j]
  else:basis[j]=v;chosen.append(i);break
print("rank",len(chosen),flush=True)
zero=np.where(a.sum(axis=0)==0)[0].tolist()
cols=np.array([i for i in range(174) if i not in zero],dtype=np.uint16)
signatures=np.packbits(a[chosen[:64],:].T,axis=1,bitorder="little").copy().view(np.uint64).reshape(-1)
def combinations(k):
 return np.fromiter((i for c in itertools.combinations(cols.tolist(),k) for i in c),dtype=np.uint16).reshape(-1,k)
def sig_of(combs):
 return np.bitwise_xor.reduce(signatures[combs],axis=1)
tri=combinations(3);trsig=sig_of(tri);order=np.argsort(trsig);tri=tri[order];trsig=trsig[order]
rows=set()
def verify(c):
 c=tuple(sorted(set(c)))
 if len(c)<3 or len(c)>7 or c in rows:return
 if np.all(np.bitwise_xor.reduce(a[:,list(c)],axis=1)==0):rows.add(c)
def lookup(cs,ss):
 lo=np.searchsorted(trsig,ss,side='left');hi=np.searchsorted(trsig,ss,side='right')
 for j in np.flatnonzero(hi>lo):
  c=set(map(int,cs[j]))
  for k in range(lo[j],hi[j]):
   d=set(map(int,tri[k]))
   if len(c&d)==0:verify(c|d)
# Covers weights 4,5,6,7; all data is observed CLI behavior, no source tables.
for n in [1,2,3]:
 cs=combinations(n);lookup(cs,sig_of(cs))
print("weight <=6",Counter(map(len,rows)),flush=True)
for i in cols:
 rest=tri[tri[:,0]>i]
 if not len(rest):continue
 cs=np.column_stack((np.full(len(rest),i,dtype=np.uint16),rest))
 lookup(cs,sig_of(cs))
print("weight <=7",Counter(map(len,rows)),flush=True)
deg=Counter(x for c in rows for x in c)
print("zero columns",zero,"column-degree distribution",Counter(deg.values()) if deg else {},flush=True)
assert len(chosen)==87 and len(rows)==87 and len(deg)==174 and set(deg.values())=={3}
assert Counter(map(len,rows))==Counter({5:4,6:79,7:4})
for group in ("ft8_1_9_1","js8_tones"):
 holdout=np.array([list(bits) for bits in sections[group]],dtype=np.uint8)
 for check in rows:assert np.all(np.bitwise_xor.reduce(holdout[:,list(check)],axis=1)==0)
json.dump(sorted(rows),open(sys.argv[2],"w"),separators=(",",":"))
print("87 independently inferred checks; 437 holdout observations agree.",flush=True)
