"""Writes sets.h: which gear belongs to which section.
Needs dump/names1.pkl. The result is kept, so build.sh does not run this."""
import pickle, struct

ROOT = "../"
# Records of the gear table. The armor comes first: its name is the name of the section.
SETS = [
    ("onryo", [88, 136, 139]), ("dragonfly", [92, 172, 175, 177, 186, 189]), ("bounty", [94, 158, 160, 164, 163]),
    ("sitturaynu", [96, 191, 193, 195]), ("taro", [98, 205, 206]), ("undying", [100, 217, 218, 220, 223, 225, 226]),
    ("spider", [102, 209, 211, 213]), ("crimson", [104, 157, 155]), ("mercenary", [106, 166, 238]),
    ("snake", [109, 381]), ("ginji", [110, 233, 234]), ("ninetail", [113, 227, 228, 229, 230, 231, 232]),
    ("fundoshi", [114]), ("wolf", [117, 118, 411, 412, 413, 474, 475]), ("western", [120, 123, 451, 408]),
    ("oyuki", [124, 240]), ("ina", [126, 392]), ("sakai", [128]), ("unrivalled", [131, 287]),
    ("unbreakable", [133, 473, 410]), ("playstation", [153, 146, 447, 448, 450, 449])]

N = pickle.load(open(ROOT + "dump/names1.pkl", "rb"))
q = lambda d, o, f="Q": struct.unpack_from("<" + f, d, o)[0]
defs = [d for _, _, d in N["gear"]]
name = [N["text"].get(q(d, 0x60)) or "" for d in defs]
used = {i for _, s in SETS for i in s}
assert len(used) == sum(len(s) for _, s in SETS) and all(q(defs[s[0]], 0x58, "I") == 8 for _, s in SETS[:-1])
rest = [i for i in range(len(defs)) if i not in used and q(defs[i], 0x58, "I") in (1, 2, 4)]
groups = [s for _, s in SETS]
groups.append([i for i in rest if "Headband" in name[i] or name[i].endswith("Patch")])
groups.append([i for i in rest if "Helmet" in name[i]])
groups.append([])  # other hats: everything for the head that is not listed
groups.append([i for i in rest if name[i].startswith("Onryō") or name[i] == "Fury Unbounded"])
code = [q(d, 0x18) & 0xFFFF for d in defs]
listed = [i for g in groups for i in g]
for i in listed: assert code[i] and code.count(code[i]) == 1, name[i]
with open(ROOT + "menu/sets.h", "w", encoding="utf-8") as f:
    f.write("/* Made by sets.py. The low 16 bits of the gear numbers of each section, 0 after each section. */\n"
            "#define ARMORS %d /* sections with the name of their armor */\n" % (len(SETS) - 1))
    f.write("static const uint16_t set_gear[] = {\n")
    for g in groups: f.write("    %s0, /* %s */\n" % ("".join("%#x, " % code[i] for i in g), ", ".join(name[i] for i in g) or "other hats"))
    f.write("};\n")
print(len(listed), "listed;", [len(g) for g in groups])
