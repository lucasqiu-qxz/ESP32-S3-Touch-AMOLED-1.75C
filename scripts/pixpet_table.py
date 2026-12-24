"""Generate an Arduino/host table from the editable project bestiary."""
import csv
from pathlib import Path
import re
from desktop_profile import write
import pixpet_economy

ROOT = Path(__file__).resolve().parents[1]


NATURES = "坦率 固执 大胆 内敛 温和 爽朗 勇敢 冷静 悠闲 胆小".split()
STATS = "生命 攻击 防御 特攻 特防 速度".split()
TIERS = ["普通", "稀有", "史诗"]
EFFECTS = dict(zip("无 吸血 中毒 虚弱 迟缓 振奋 护盾".split(),
                   "None Drain Poison Weaken Slow Boost Guard".split()))


def rows_from(path):
    with path.open(encoding="utf-8-sig", newline="") as f:
        return list(csv.reader(f))[1:]


def phrase(s, limit):
    if not re.fullmatch(r"[\u3400-\u9fff]{1,%d}" % limit, s):
        raise ValueError(f"Use 1..{limit} Chinese characters: {s}")
    return '"' + s + '"'


def gameplay(folder):
    lines = ['inline constexpr Technique moves[] = {']
    levels = set()
    pools = set()
    for i, row in enumerate(rows_from(folder / "skills.csv")):
        key, name, tier, level, power, pp, atk, defense, match, detail, effect, percent, turns = row
        level, power, pp = int(level), int(power), int(pp)
        percent, turns = int(percent), int(turns)
        if (int(key) != i or i >= 32 or not 1 <= level <= 99 or level in levels or
                not 0 <= power <= 100 or not 1 <= pp <= 99 or defense not in ("防御", "特防")):
            raise ValueError("Invalid skill entry: " + name)
        if (effect not in EFFECTS or
                (effect == "无" and (percent or turns or not power)) or
                (effect == "吸血" and (not 1 <= percent <= 100 or turns or not power)) or
                (effect not in ("无", "吸血") and (not 1 <= percent <= 99 or not 1 <= turns <= 9))):
            raise ValueError("Invalid skill effect: " + name)
        if not i and (name, level, power, pp, effect) != ("抓", 1, 20, 20, "无"):
            raise ValueError("Slot zero must be the starter")
        levels.add(level)
        if i:
            pools.add(tier)
        lines.append('    {%s,%d,%d,%d,%d,%d,%d,%d,%s,Effect::%s,%d,%d},' % (
            phrase(name,4), TIERS.index(tier), level, power, pp, STATS.index(atk),
            STATS.index(defense), NATURES.index(match), phrase(detail,13),
            EFFECTS[effect], percent, turns))
    if pools != set(TIERS):
        raise ValueError("Each skill tier needs a non-starter")
    lines += ['};', 'inline constexpr Rating bands[] = {']
    odds = [0]*3
    last = 0
    rating = rows_from(folder / "ratings.csv")
    if [row[0] for row in rating] != ["D","C","B","A","S","SS"]:
        raise ValueError("Keep the six rating rows in ascending order")
    for i,(name, floor, *weights) in enumerate(rating):
        floor = int(floor)
        if not last < floor <= 100 or len(weights) != 3:
            raise ValueError("Invalid rating threshold")
        last = floor
        for j,w in enumerate(map(int, weights)):
            if not 0 <= w <= 100 or (w and not (0,2,3)[j] <= i <= (3,4,5)[j]):
                raise ValueError("Invalid rating probability")
            odds[j] += w
        lines.append('    {"%s",%d,{%s}},' % (name, floor, ','.join(str(int(w)) for w in weights)))
    if odds != [100]*3:
        raise ValueError("Each tier's rating weights must sum to 100")
    lines += ['};','inline constexpr const char *speech[][13] = {']
    quotes = rows_from(folder / "dialogue.csv")
    if [r[0] for r in quotes] != NATURES:
        raise ValueError("Keep dialogue.csv in nature order")
    for nature,*phrases in quotes:
        if len(phrases) != 13:
            raise ValueError("Expected 10 friendly and 3 fast messages for " + nature)
        lines.append('    {' + ','.join(phrase(p,12) for p in phrases) + '},')
    return lines + ['};']


def encounters(folder):
    curve, = rows_from(folder / "experience.csv")
    values = list(map(int, curve))
    if (len(values) != 8 or any(not 1 <= v <= 255 for v in values)
            or not values[5] <= 100 <= values[6]):
        raise ValueError("Invalid experience curve")
    lines = ['inline constexpr ExperienceCurve xpCurve = {' + ','.join(map(str, values)) + '};',
             'inline constexpr Habitat maps[] = {']
    last = 0
    maps = rows_from(folder / "maps.csv")
    for i, (key, name, low, high, ids) in enumerate(maps):
        group = list(map(int, ids.split()))
        if (int(key) != i or not 1 <= len(group) <= 12 or len(set(group)) != len(group)
                or any(x not in range(12) for x in group)
                or int(low) != last+1 or not int(low) <= int(high) <= 99):
            raise ValueError("Check map levels and IDs")
        last = int(high)
        lines.append('    {%s,%d,%d,%d,{%s}},' % (
            phrase(name,4), int(low), last, len(group), ','.join(map(str,group))))
    if last != 99 or len(maps) != 6:
        raise ValueError("Six maps must cover levels 1 through 99")
    lines += ['};', 'inline constexpr Gym gyms[] = {']
    last = 0
    gyms = rows_from(folder / "gyms.csv")
    if len(gyms) != 12:
        raise ValueError("Keep the 12 gym IDs")
    for i, (key, name, pet, lv, nature, pct, train) in enumerate(gyms):
        if (int(key) != i or int(pet) not in range(12) or not last < int(lv) <= 99
                or not 1 <= int(pct) <= 100 or not 0 <= int(train) <= 21):
            raise ValueError("Check gym levels, training and IDs")
        last = int(lv)
        lines.append('    {%s,%d,%d,%d,%d,%d},' % (
            phrase(name,3), int(pet), last, NATURES.index(nature), int(pct), int(train)))
    return lines + ['};']


def generate(out, source=ROOT / "docs/ai/pets.csv"):
    with source.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.reader(stream)
        next(reader)
        rows = list(reader)
    if len(rows) != 12:
        raise ValueError("pets.csv needs 12 stable IDs matching art.hpp and saved IDs")
    lines = ['#pragma once', 'inline constexpr Kind kinds[] = {']
    common = set()
    for i, row in enumerate(rows):
        index, name, tier, *stats, event, experience = row
        grade = ["普通", "稀有", "史诗"].index(tier)
        if int(index) != i or not re.fullmatch(r"[\u3400-\u9fff]{1,4}", name):
            raise ValueError(f"Invalid pet id/name at row {i+2}")
        stats = [int(x) for x in stats]
        if len(stats) != 6 or any(not 1 <= x <= 255 for x in stats):
            raise ValueError(f"Invalid stats for {name}")
        seasonal = ["常驻", "圣诞"].index(event)
        if not seasonal:
            common.add(grade)
        if not 1 <= int(experience) <= 250:
            raise ValueError("Check experience multiplier")
        lines.append('    {%s,%d,%d,{%s},%d},' % (
            phrase(name,4), grade, seasonal, ','.join(map(str,stats)), int(experience)))
    if len(common) != 3:
        raise ValueError("Every tier needs at least one year-round pet")
    # Private rewards have stable IDs beyond the public bestiary and encounter pools.
    lines.extend(['    {"可达鸭",2,0,{100,82,92,132,108,94},150},',
                  '    {"lulu猪",2,0,{134,108,112,84,106,62},150},'])
    extra, art = pixpet_economy.companions(ROOT / "docs/ai", rows)
    lines.extend(extra)
    lines.append("};")
    lines.extend(art)
    lines.extend(gameplay(ROOT / "docs/ai"))
    lines.extend(encounters(ROOT / "docs/ai"))
    lines.extend(pixpet_economy.generate(ROOT / "docs/ai"))
    content = "\n".join(lines) + "\n"
    out.mkdir(exist_ok=True, parents=True)
    write(out / "pixpet_table.hpp", content)
    return content


if __name__ == "__main__":
    generate(ROOT / ".pio/host")
