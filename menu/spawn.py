"""Writes spawn.h: the rows and keys of the spawn pages. Run it by hand after a change.
A key names an entry of the game's cast list: a character with clothes, weapons and settings. It is the hash of the entry's name;
entries whose name is not known are given by number. Every key is checked against the list of the game (dump/castsites.pkl)."""
import pickle
import struct

# page: (name in the menu, cast entry, its character file, metres in front of the player)
PAGES = {
    "P_FOES": [("Bandit", 0xa2beaa7edbff7df7, "npc_bandit", 4), ("Bandit archer", "bandit_archer", "npc_bandit", 8),
               ("Bandit brute", "bandit_heavy", "npc_bandit_brute", 4), ("Bandit axe brute", "bandit_heavy_axe", "npc_bandit_brute", 4),
               ("Ronin", "ronin_katana_elite", "npc_ronin", 4), ("Ronin leader", "ronin_katana_leader", "npc_ronin", 4),
               ("Ronin spearman", "ronin_spear_elite", "npc_ronin", 4), ("Ronin kusarigama", "ronin_kusarigama_elite", "npc_ronin", 4),
               ("Ronin archer", "ronin_archer", "npc_ronin", 8), ("Ronin gunner", "ronin_gunner", "npc_ronin", 8),
               ("Ninja", 0xd6042ed2549f1045, "npc_ninja", 4), ("Ninja kusarigama", 0xaee7220d072251dc, "npc_ninja", 4),
               ("Ninja archer", "ninja_archer", "npc_ninja", 8), ("Ninja brute", 0x2173d76dbafd72d, "ninja_brute", 4),
               ("Raider", "raider_skirmisher_elite", "raider", 4), ("Raider shield", "raider_shield_elite", "raider", 4),
               ("Raider archer", "raider_archer", "raider", 8), ("Raider brute", 0x576fd177fd9ce672, "raider_brute", 4),
               ("Viper", "viper_skirmisher_elite", "viper", 4), ("Viper shield", "viper_shield_elite", "viper", 4),
               ("Viper archer", "viper_archer", "viper", 8), ("Viper brute", 0x43ec46cd908e2f06, "viper_brute", 4),
               ("Saito swordsman", "gun_sword_elite", "saito_army", 4), ("Saito spearman", "gun_spear_elite", "saito_army", 4),
               ("Saito odachi", "gun_odachi_elite", "saito_army", 4), ("Saito gunner", "gun_gunner", "saito_army", 8),
               ("Saito brute", 0xf6fa34b0e0f962d5, "saitoarmy_brute", 4), ("Matsumae soldier", "matsumae_katana_elite", "matsumae", 4),
               ("Matsumae archer", "matsumae_archer", "matsumae", 8), ("Eastern soldier", 0x13a77af8912fda6a, "eastarmy", 4),
               ("Western soldier", 0x51146e261c18bdb9, "westarmy", 4), ("Brute", 0x544e1993e1d963e1, "npc_brute", 4),
               ("Brute 150", 0x1cbaadfef32e9fb5, "npc_brute_150", 4), ("Brute 225", 0x1cbaadfef32ec664, "npc_brute_225", 4)],
    "P_BOSSES": [("Lord Saito", 0x2bd19d0e429fbbe0, "saito", 5), ("The Snake", "fr_boss", "snake", 5),
                 ("The Spider", 0x24d5a5de8fe193ea, "spider", 5), ("The Dragon", 0x24d5a5dc1d6e2bd5, "dragon", 5),
                 ("The Kitsune (Dojun)", "nv_boss", "dojun", 5), ("Izumo", "cv_boss", "izumo", 5), ("Nagato", "nagato", "nagato", 5)],
    "P_CAST": [("Spear sensei", 0x8fc3a47d03ce3be8, "spear_sensei", 4), ("Odachi sensei", 0x10e3aa06f6207195, "odachi_sensei", 4),
               ("Kusarigama sensei", 0xf156ed000d211e59, "kusarigama_sensei", 4),
               ("Dual katana sensei", 0x32bdec4a6138fd57, "dualwield_sensei", 4), ("Garden sensei", 0x9d0f12cabe52bfb1, "garden_sensei", 4),
               ("Jubei", "jubei", "jubei", 4), ("Oyuki", 0xa5813a47d7112a0f, "oyuki", 4),
               ("Nobushige", 0xcbade86037f2ee26, "nobushige", 4), ("Jin", "npc_jin", "npc_jin", 4)],
    "P_LEGENDS": [("Oni lord", "oni_lord", "legends_oni_lord", 6), ("Oni berserker", "oni_berserker", "legends_oni_berserker", 6),
                  ("Oni summoner", "oni_summoner", "legends_oni_summoner", 6), ("Onibi keeper", "onibi_keeper", "legends_onibi_keeper", 6),
                  ("Yuki-onna", 0xe228d79e62a038fc, "legends_yuki_onna", 6), ("Giant Oni", "giant_oni", "legends_giant_oni", 15),
                  ("Giant Kitsune", "giant_kitsune", "legends_giant_kitsune", 15), ("Giant Spider", "giant_spider", "legends_giant_spider", 15),
                  ("Giant Snake", "giant_snake", "legends_giant_snake", 15), ("Giant Dragon", "giant_dragon", "legends_giant_dragon", 15),
                  ("Giant Saito", "giant_saito", "legends_giant_saito", 15), ("Giant, large", "legends_giant_large", "legends_giant_large", 15),
                  ("Giant, thin", "legends_giant_thin", "legends_giant_thin", 15)],
    "P_BEASTS": [("Bear", "bear", "bear_g2", 6), ("Bear cub", "bear_cub", "bear_cub_g2", 4), ("Wolf", "wolf", "wolf_g2", 4),
                 ("Fox", "fox", "fox_g2", 4), ("Dog", "dog", "kaiken", 4), ("Deer", "deer", "deer", 5), ("Ox", "ox", "ox", 5),
                 ("Horse", "horse", "horse_g2", 5)],
}


def key(name):
    if isinstance(name, int):
        return name
    h = 0
    for c in name:
        h = (h * 101 + ord(c)) & (1 << 64) - 1
    return h


cast = {x[0]: x for x in pickle.load(open("../dump/castsites.pkl", "rb"))[1]}
rows, keys = [], []
for page, people in PAGES.items():
    for name, entry, file, metres in people:
        site = cast[key(entry)]
        assert site[5] == key(file) and len(name) < 24 and metres < 16, name
        assert not 1 <= struct.unpack_from("b", site[6], 0xB8)[0] <= 3, name  # such a site refuses a second one
        rows.append('    {"%s", %s, A_SPAWN, %d | %d << 8}, \\' % (name, page, len(keys), metres))
        keys.append("    %#x, /* %s, %s */" % (key(entry), name, file))
assert len(set(keys)) == len(keys) <= 256
with open("spawn.h", "w", newline="\n") as f:
    f.write("/* Made by spawn.py. Rows for items[]: number in spawn_key, metres << 8. */\n"
            "#define SPAWN_ROWS \\\n" + "\n".join(rows) + "\n\nstatic const uint64_t spawn_key[] TABLE = {\n" + "\n".join(keys) + "\n};\n")
print(len(keys), "characters")
