"""Compile the editable economy and calendar into integers for the ESP32."""
import csv
import datetime as dt
import math
import re

MOTIFS = "帽兔衣狮巾灯镜心花翼环叶蝶笠包蛋鸡尾舟粽链角虹熊球星礼结鸟月扇焰鱼鞋瓜尖幽圆糕饺糖饭碗饼串杯果冻堡肉圈冠"


def text(value, limit=9):
    if not re.fullmatch(r"[\u3400-\u9fff]{1,%d}" % limit, value):
        raise ValueError("Invalid label " + value)
    return '"' + value + '"'


def numbers(row, limits):
    values = list(map(int, row))
    if len(values) != len(limits) or any(not lo <= n <= hi for n, (lo, hi) in zip(values, limits)):
        raise ValueError("Out of range: " + str(row))
    return values


def buildings(settings, rows):
    unlock, land, step, tap, maximum, coeff, first, growth, time, target = settings
    ints = numbers([unlock, land, step, tap, maximum, target],
                   [(1, 10**8), (1, 10**7), (0, 10**7), (1, 3600), (2, 30), (1, 10**9)])
    coeff, first, growth, time = map(float, (coeff, first, growth, time))
    if not (0 < coeff <= 10 and 0 < first <= 10 and 1 < growth <= 10 and 0 <= time <= 10):
        raise ValueError("Check logarithmic coefficient, price and time multipliers")
    lines = ["inline constexpr unsigned unlockAt=%d, landPrice=%d, landStep=%d, tapSeconds=%d, maxBuildingLevel=%d, freedomDaily=%d;" % tuple(ints),
             "struct Stage { unsigned fee, seconds, output, bonus; };",
             "struct Building { const char *name,*tier; unsigned period,axis; Stage stages[maxBuildingLevel]; };",
             "inline constexpr Building buildings[]={",
             '    {"购地","",0,0,{}},{"空地","",0,0,{}},']
    if len(rows) != 8:
        raise ValueError("Expected building IDs 2..9")
    for i, row in enumerate(rows, 2):
        key, name, tier, *data = row
        price, hours, pay, seconds, axis, base, delta = numbers(data, [
            (1, 10**8), (0, 24), (0, 10**8), (1, 86400), (0, 4), (0, 100), (0, 100)])
        if (int(key) != i or (axis != (i-4 if 5 <= i <= 8 else 0)) or
                (axis and (hours or pay or not base or not delta)) or
                (not axis and (not hours or 24 % hours or not pay or base or delta))):
            raise ValueError("Invalid building " + name)
        lines.append("    {%s,%s,%d,%d,{" % (text(name, 4), text(tier, 2), hours*3600, axis))
        previous = 0
        for level in range(1, ints[4]+1):
            fee = price if level == 1 else price * first * growth**(level-2)
            output = int(pay * (1 + coeff * math.log(level)) + .5)
            stage = numbers([int(fee+.5), int(seconds*(1+time*(level-1))+.5), output, base+delta*(level-1)],
                            [(1, 10**9), (1, 10**7), (0, 10**9), (0, 500)])
            if pay and output <= previous:
                raise ValueError("Increase base yield or coefficient for " + name)
            previous = output
            lines.append("        {%d,%d,%d,%d}," % tuple(stage))
        lines.append("    }},")
    return lines + ["};"]


def easter(year):
    # Gregorian computus, using the century corrections for 1900..2099.
    a = year % 19
    b = (19*a + 24) % 30
    c = (2*(year % 4) + 4*(year % 7) + 6*b + 5) % 7
    if c == 6 and (b == 29 or b == 28 and a > 10):
        c -= 7
    return dt.date(year, 3, 22) + dt.timedelta(days=b+c)


def festival_date(year, name, rule, lunar):
    if rule == "复活节":
        return easter(year)
    if rule == "农历":
        rule = lunar[str(year)][name]
    parts = rule.split("-")
    if len(parts) == 2:
        return dt.date(year, *map(int, parts))
    month, day, nth = parts
    start = dt.date(year, int(month), 1)
    offset = ({"Sun": 6, "Thu": 3}[day]-start.weekday()) % 7 + 7*(int(nth)-1)
    result = start + dt.timedelta(days=offset)
    if result.month != start.month:
        raise ValueError(rule)
    return result


def shop(folder, config, foods, mood):
    xp, inc, cap, reward, penalty, chance, tries, gift, decay, lead, span, hat, meal, pack, gain, exp = numbers(
        config, [(1, 999), (0, 100), (2, 30), (1, 255), (0, 255), (0, 100), (1, 255),
                 (1, 1000000), (1, 65535), (0, 30), (1, 60), (1, 10**7), (1, 10**7), (1, 99), (1, 100), (1, 255)])
    if lead >= span or len(foods) != 7:
        raise ValueError("Check event window and food slots")
    lines = ["inline constexpr unsigned bondBase=%d, bondStep=%d, bondCap=%d, shakeReward=%d, shakeLoss=%d, shakeChance=%d, shakeLimit=%d, snackEvery=%d, hungerSeconds=%d, eventLead=%d, eventDays=%d;" %
             (xp, inc, cap, reward, penalty, chance, tries, gift, decay, lead, span),
             "struct Offer {const char *name; unsigned price; uint8_t pack,initial,gain,xp,level,event,icon; uint16_t color;};",
             "enum class Motif { None," + ",".join("M" + ch for ch in MOTIFS) + " };"]
    dishes, clothes = [], []

    def offer(name, cost, qty, start, full, points, lv, event, motif, color):
        icon = 1+MOTIFS.index(motif) if motif else 0
        return "    {%s,%d,%d,%d,%d,%d,%d,%d,%d,0x%04X}," % (
            text(name), cost, qty, start, full, points, lv, event, icon, color)

    for i, row in enumerate(foods):
        key, name, price, count, initial, hunger, points, level, outfit, fee = row
        data = numbers([price, count, initial, hunger, points, level],
                       [(1, 10**7), (1, 99), (0, 255), (1, 100), (1, 255), (1, cap)])
        if int(key) != i or bool(outfit) != (i >= 4) or (i < 4 and int(level) != 1):
            raise ValueError("Check food ID, level or outfit " + name)
        color = [0xFC53, 0x619C, 0xE969][i-4] if outfit else 0
        dishes.append(offer(name, *data, 0, "冻杯糕"[i-4] if outfit else "", color))
        if outfit:
            cost, = numbers([fee], [(1, 10**7)])
            clothes.append(offer(outfit, cost, 1, 0, 0, 0, int(level), 0, "花衣冠"[i-4], color))

    with (folder / "festivals.csv").open(encoding="utf-8-sig", newline="") as f:
        events = list(csv.reader(f))[1:]
    with (folder / "lunar.csv").open(encoding="utf-8-sig", newline="") as f:
        lunar = {row["公历年"]: row for row in csv.DictReader(f)}
    if len(events) != 17:
        raise ValueError("Preserve event IDs 0..16")
    for i, (key, name, rule, color, dress, snacks) in enumerate(events):
        if int(key) != i or not re.fullmatch("[A-Fa-f0-9]{4}", color):
            raise ValueError(name)
        for target, items in ((clothes, dress), (dishes, snacks)):
            group = items.split()
            if not 1 <= len(group) <= 6:
                raise ValueError("Each festival needs 1..6 offers per type")
            for spec in group:
                label, icon = spec.split(":")
                if len(icon) != 1:
                    raise ValueError(spec)
                values = (meal, pack, 0, gain, exp) if target is dishes else (hat, 1, 0, 0, 0)
                target.append(offer(label, *values, 1, i+1, icon, int(color, 16)))
            target.extend(["    {},"]*(6-len(group)))
    interval, rice, gain, *values = mood
    interval, gain = numbers([interval, gain], [(1, 10**8), (1, 100)])
    limits = numbers(values[:4], [(1, 100)]*4)
    rates = numbers(values[4:], [(1, 500)]*5)
    if sorted(set(limits)) != limits or sorted(rates) != rates:
        raise ValueError("Check mood thresholds and rates")
    lines += [f"inline constexpr unsigned knockStep={interval}, dressPrice={hat};",
              "inline constexpr unsigned moodStarts[]={0,%d,%d,%d,%d}, moodRates[]={%d,%d,%d,%d,%d};" % tuple(limits+rates),
              "inline constexpr Offer menuFood[]={", *dishes, offer(rice, 0, 0, 0, gain, 0, 1, 0, "饭", 0xFA87), "};",
              "inline constexpr Offer outfits[]={", *clothes, "};",
              "inline constexpr const char *festivalNames[]={" + ",".join(text(row[1], 5) for row in events) + "};",
              "inline constexpr uint16_t festivalOrdinal[][17]={"]
    for year in range(2024, 2100):
        dates = [festival_date(year, row[1], row[2], lunar) for row in events]
        lines.append("    {" + ",".join(str(d.timetuple().tm_yday) for d in dates) + "},")
    return lines + ["};"]


def companions(folder, pets):
    with (folder / "festival_pets.csv").open(encoding="utf-8-sig", newline="") as f:
        extra = list(csv.reader(f))[1:]
    with (folder / "festivals.csv").open(encoding="utf-8-sig", newline="") as f:
        events = list(csv.reader(f))[1:]
    names = [row[1] for row in events]
    groups = [[] for _ in events]
    groups[names.index("圣诞节")] = [8, 9, 10, 11]
    lines, art = [], []
    for i, (key, event, label, template, body, color, mark) in enumerate(extra, 14):
        e = names.index(event)
        if (int(key) != i or not re.fullmatch("[A-Fa-f0-9]{4}", color) or len(body)!=1 or
                len(mark)!=1 or int(template) not in range(12)):
            raise ValueError("Invalid festival pet " + label)
        template = int(template)
        groups[e].append(i)
        tier = ["普通", "稀有", "史诗"].index(pets[template][2])
        lines.append('    {%s,%d,true,{%s},%d},' % (
            text(label, 4), tier, ",".join(str(int(v)) for v in pets[template][3:9]), int(pets[template][10])))
        art.append("    {%d,%d,%d,0x%s,0x%s}," % (e+1, "猫兔兽团鸟灵鹿".index(body),
                                                MOTIFS.index(mark)+1, color, events[e][3]))
    if len(extra)!=48 or [r[9] for r in pets]!=["常驻"]*8+["圣诞"]*4:
        raise ValueError("Keep the original Christmas IDs 8..11")
    pools = []
    for j, group in enumerate(groups):
        tiers = [pets[g if g<12 else int(extra[g-14][3])][2] for g in group]
        if tiers != (["普通"] if names[j]=="圣诞节" else []) + ["普通", "稀有", "史诗"]:
            raise ValueError("Check pool order: " + names[j])
        pools.append("    {%d,{%s}}," % (len(group), ",".join(map(str, group))))
    return lines, ["struct FestivalArt {uint8_t event,body,icon; uint16_t color,accent;};",
                   "inline constexpr FestivalArt festivalArt[]={",*art,"};",
                   "struct FestivalPool {uint8_t count,ids[4];};",
                   "inline constexpr FestivalPool festivalPools[]={",*pools,"};"]


def generate(folder):
    blocks = re.findall(r"^```csv\n(.*?)^```$", (folder / "BALANCE.md").read_text(encoding="utf-8-sig"), re.S | re.M)
    (settings,), rows, (care,), foods, (mood,), (pool,) = [list(csv.reader(block.splitlines()))[1:] for block in blocks]
    cost, common, rare, epic, refund = numbers(pool, [(1, 10**8)]+[(1, 98)]*3+[(1, 10**8)])
    if common+rare+epic!=100 or common%2 or refund>=cost:
        raise ValueError("Check festival pool odds and refund")
    return buildings(settings, rows) + shop(folder, care, foods, mood) + [
        "inline constexpr unsigned festivalPrice=%d, festivalOdds[]={%d,%d,%d}, festivalRefund=%d;" %
        (cost, common, rare, epic, refund)]
