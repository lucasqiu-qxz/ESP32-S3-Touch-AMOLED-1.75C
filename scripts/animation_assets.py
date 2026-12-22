"""Read GIF/TIFF containers. Preserve compressed LZW data for decoding on the S3."""
import struct


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def gif_frames(data):
    require(data[:6] in (b"GIF87a", b"GIF89a"), "Invalid GIF")
    width, height, flags = struct.unpack_from("<HHB", data, 6)
    pos = 13

    def palette(flags):
        nonlocal pos
        if not flags & 128:
            return None
        length = 6 << (flags & 7)
        pos += length
        return data[pos-length:pos]

    def blocks():
        nonlocal pos
        result = bytearray()
        while data[pos]:
            size = data[pos]
            pos += 1
            result += data[pos:pos+size]
            pos += size
        pos += 1
        return bytes(result)

    global_table = palette(flags)
    delay = 60
    while data[pos] != 59:
        if data[pos] == 33:
            kind = data[pos+1]
            pos += 2
            buf = blocks()
            if kind == 249:
                require(not buf[0] & 1, "Export opaque full-frame GIFs")
                delay = max(20, int.from_bytes(buf[1:3], "little") * 10)
            continue
        require(data[pos] == 44, "Missing GIF descriptor")
        x, y, w, h, flags = struct.unpack_from("<4HB", data, pos+1)
        pos += 10
        require((x,y,w,h) == (0,0,width,height) and not flags & 64,
                "Export non-interlaced, full-frame GIFs")
        colors = palette(flags) or global_table
        bits = data[pos]
        pos += 1
        require(colors and 2 <= bits <= 8, "Invalid GIF palette")
        yield w, h, colors, delay, bits, [(blocks(), w*h)]


def tif_frames(data):
    require(data[:4] == b"II*\x00", "Expected little-endian classic TIFF")
    offset, visited = struct.unpack_from("<I", data, 4)[0], set()
    while offset:
        require(offset not in visited, "Circular TIFF directory")
        visited.add(offset)
        n = struct.unpack_from("<H", data, offset)[0]
        tags = {}
        for i in range(n):
            entry = offset + 2 + 12*i
            tag, kind, count, value = struct.unpack_from("<HHII", data, entry)
            if kind not in (3, 4):
                continue
            pos = value if count * (2 if kind == 3 else 4) > 4 else entry+8
            tags[tag] = struct.unpack_from("<%d%s" % (count, "H" if kind == 3 else "I"), data, pos)
        offset = struct.unpack_from("<I", data, offset+2+12*n)[0]
        w, h = tags[256][0], tags[257][0]
        require(tags[258] == (8,) and tags[259] == (5,) and tags[262] == (3,)
                and tags.get(317, (1,)) == (1,) and len(tags[320]) == 768,
                "Use 8-bit indexed LZW TIFF with no predictor")
        colors = bytes(tags[320][i+channel*256] >> 8 for i in range(256) for channel in range(3))
        strips, rows = [], tags[278][0]
        for j, (pos, length) in enumerate(zip(tags[273], tags[279])):
            require(pos + length <= len(data) and j*rows < h, "Invalid TIFF strip")
            strips.append((data[pos:pos+length], min(rows,h-j*rows)*w))
        require(sum(pixels for _,pixels in strips) == w*h, "Incomplete TIFF")
        yield w, h, colors, 60, 8, strips


def generate(root, out):
    lines = ["#pragma once", "namespace clips {",
             "struct Strip { const uint8_t *bytes; uint32_t size, pixels; };",
             "struct Frame { const Strip *strips; const uint16_t *palette; uint16_t ms; uint8_t count, bits; };"]
    tables = {}
    for name, source, parser in [("tiff", "orbit.tif", tif_frames), ("gif", "ribbon.gif", gif_frames)]:
        frames = []
        for idx, (w,h,colors,ms,bits,strips) in enumerate(parser((root/"media"/source).read_bytes())):
            require((w,h) == (240,240) and len(strips) < 256, "Expected 240 x 240 frames")
            if colors not in tables:
                table = "palette%d" % len(tables)
                tables[colors] = table
                values = [((r&248)<<8) | ((g&252)<<3) | (b>>3) for r,g,b in
                          zip(colors[::3], colors[1::3], colors[2::3])]
                lines.append("inline constexpr uint16_t %s[256]={%s};" % (table, ",".join(map(str,values))))
            blocks = []
            key = name + str(idx)
            for j, (payload, pixels) in enumerate(strips):
                symbol = key + "_" + str(j)
                lines.append("inline constexpr uint8_t %s[]={" % symbol)
                for begin in range(0, len(payload), 64):
                    lines.append(",".join(map(str,payload[begin:begin+64]))+",")
                lines.append("};")
                blocks.append("{%s,%d,%d}" % (symbol,len(payload),pixels))
            lines.append("inline constexpr Strip %s[]={%s};" % (key, ",".join(blocks)))
            frames.append("{%s,%s,%d,%d,%d}" % (key,tables[colors],ms,len(strips),bits))
        require(len(frames) > 1, "Animation needs multiple frames")
        lines.append("inline constexpr Frame %s[]={%s};" % (name, ",".join(frames)))
    data = ("\n".join(lines)+"\n}\n").encode("ascii")
    if not out.exists() or out.read_bytes() != data:
        out.write_bytes(data)
