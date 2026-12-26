# cmpcpu.py ours mame : compares cputest's two traces, step by step. There are no interrupts, so every step
# should be the same : the PC and R0-R6 (the flags are copied into R2). Ours has SDBD and its instruction as one.
# Only new differences are listed : one already there in the same register is left out.
import collections,re,sys
def read(name,isOurs):
    out = []
    for l in open(name):
        r = re.findall(r"R\d=([0-9A-F]{4})",l)
        if len(r) < 7: continue
        pc = int(l[:4] if isOurs else re.search(r" ([0-9A-F]{4}):",l)[1],16)
        if "SDBD" in l: continue
        out.append((pc,[int(x,16) for x in r[:7]],l.rstrip()))
    return out
a,b = read(sys.argv[1],True),read(sys.argv[2],False)
names = [s[2].split(":")[1].strip() for s in b]
wrong = collections.OrderedDict();old = set();steps = 0
for i in range(min(len(a),len(b))):
    steps += 1
    if a[i][0] - b[i][0] not in (0,1): print("They part at step",i,"\n ours",a[i][2],"\n mame",b[i][2]);break
    now = {(r,x ^ y) for r,(x,y) in enumerate(zip(a[i][1],b[i][1])) if x != y}
    for r,x in now - old:
        k = names[i - 2] + " ; " + names[i - 1] if names[i - 1].startswith("GSWD") else names[i - 1]
        wrong.setdefault((k,"R%d by %04X" % (r,x)),[0,b[i - 2][2],a[i][2],b[i][2]])[0] += 1
    old = now
    if a[i][0] == b[i][0] == 0x1033: print("Both got to the end");break
for k,(n,x,y,z) in wrong.items(): print("%d times after %s : %s\n   before %s\n   ours   %s\n   mame   %s" % (n,*k,x,y,z))
print(steps,"steps compared,",len(set(names[:steps])),"kinds of instruction,",sum(w[0] for w in wrong.values()),"new differences")
