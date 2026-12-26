# *******************************************************************************************
#
#       python3 asm1610.py <source> <binary>
#
#       Assembles what cputest.asm uses of as1600's syntax (which isn't installed here), for
#       $1000, as 4096 words, high byte first : the size and form of the Exec's ROM.
#
# *******************************************************************************************
import re,sys

SINGLE = { "DIS":3,"EIS":2,"SDBD":1,"CLRC":6,"SETC":7,"NOP":0x34 }
REGISTER = { "INCR":0x08,"DECR":0x10,"COMR":0x18,"NEGR":0x20,"ADCR":0x28,"GSWD":0x30,"RSWD":0x38 }
SHIFT = { "SWAP":0x40,"SLL":0x48,"RLC":0x50,"SLLC":0x58,"SLR":0x60,"SAR":0x68,"RRC":0x70,"SARC":0x78 }
TWO = { "MOVR":0x080,"ADDR":0x0C0,"SUBR":0x100,"CMPR":0x140,"ANDR":0x180,"XORR":0x1C0 }
MEMORY = { "MVI":0x280,"ADD":0x2C0,"SUB":0x300,"CMP":0x340,"AND":0x380,"XOR":0x3C0 }
BRANCH = "B BC BOV BPL BEQ BLT BLE BUSC NOPP BNC BNOV BMI BNEQ BGE BGT BESC".split()

def expand(text):
    """The two macros, op and br, and the @@ labels, which are local to each use."""
    macros,out,name,uses = {},[],None,0
    for line in text.split("\n"):
        line = re.sub(r";.*","",line).rstrip()
        m = re.match(r"\s+MACRO\s+(\w+)",line)
        if m: name = m[1];macros[name] = [];continue
        if name is not None:
            if line.strip() == "ENDM": name = None
            else: macros[name].append(line)
            continue
        m = re.match(r"\s+(\w+)\s+(.*)",line)
        if m and m[1] in macros:
            uses += 1
            out += [l.replace("%x%",m[2].strip("{} ")).replace("@@","local%d_" % uses) for l in macros[m[1]]]
        else: out.append(line)
    return out

def assemble(lines,labels,final):
    words,pc,sdbd = {},0x1000,False
    def value(s):
        s = s.strip().lstrip("#")
        if s.startswith("$"): return int(s[1:],16)
        if s.isdigit(): return int(s)
        if s in labels: return labels[s]
        if final: raise SystemExit("Unknown : " + s)
        return 0x1000
    reg = lambda s: int(re.fullmatch(r"\s*R(\d)\s*",s)[1])
    for line in lines:
        m = re.match(r"([\w@]+):?(.*)",line)
        if m and not line[0].isspace(): labels[m[1]] = pc;line = m[2]
        if not line.strip(): continue
        op,_,rest = line.strip().partition(" ")
        args = [a.strip() for a in rest.split(",")] if rest.strip() else []
        if op in ("ROMW","ORG"): continue
        wasSDBD,sdbd = sdbd,op == "SDBD"
        if op == "DECLE": code = [value(a) for a in args]
        elif op in SINGLE: code = [SINGLE[op]]
        elif op in REGISTER: code = [REGISTER[op] + reg(args[0])]
        elif op in SHIFT: code = [SHIFT[op] + (4 if len(args) > 1 else 0) + reg(args[0])]
        elif op == "TSTR": code = [0x080 + reg(args[0]) * 9]
        elif op == "JR": code = [0x087 + reg(args[0]) * 8]
        elif op == "PSHR": code = [0x270 + reg(args[0])]
        elif op == "PULR": code = [0x2B0 + reg(args[0])]
        elif op in TWO: code = [TWO[op] + reg(args[0]) * 8 + reg(args[1])]
        elif op == "MVO": code = [0x240 + reg(args[0]),value(args[1])]
        elif op == "MVO@": code = [0x240 + reg(args[1]) * 8 + reg(args[0])]
        elif op in BRANCH:
            distance = value(args[0]) - (pc + 2) if args else 0
            code = [0x200 + BRANCH.index(op) + (0x20 if distance < 0 else 0),distance if distance >= 0 else -1 - distance]
        elif op in ("J","JSR","JSRD"):
            to = value(args[-1])
            code = [4,((3 if op == "J" else reg(args[0]) - 4) << 8) | ((to >> 10) << 2) | (2 if op == "JSRD" else 0),to & 0x3FF]
        elif op == "MVII" or (op.endswith("I") and op[:-1] in MEMORY and op != "MVI"):
            n = value(args[0]);base = MEMORY["MVI" if op == "MVII" else op[:-1]] + 0x38 + reg(args[1])
            code = [base,n & 0xFF,n >> 8] if wasSDBD else [base,n]
        elif op in MEMORY: code = [MEMORY[op] + reg(args[1]),value(args[0])]
        elif op.endswith("@") and op[:-1] in MEMORY: code = [MEMORY[op[:-1]] + reg(args[0]) * 8 + reg(args[1])]
        else: raise SystemExit("What is " + line)
        for w in code: words[pc] = w & 0xFFFF;pc += 1
    return words

lines = expand(open(sys.argv[1]).read())
labels = {}
assemble(lines,labels,False)
words = assemble(lines,labels,True)
with open(sys.argv[2],"wb") as f:
    for a in range(0x1000,0x2000): f.write(words.get(a,0).to_bytes(2,"big"))
print(len(words),"words")
