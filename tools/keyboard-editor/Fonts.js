// The fonts of the labels as the editor shows them: the browser's own (the default), a font of the computer (Chrome and
// Edge list them by queryLocalFonts, once allowed), a font file (TTF, OTF, a collection), or a font of DGX (the C that
// DGX's font2c writes, or the JSON of DGX-GE's dgx_ge_font.py), drawn pixel for pixel as DGX draws it: font.c of DGX,
// dgx_font_glyph, dgx_font_bounds and dgx_font_draw, step for step, its soft edges over a paper too. Of a font file the tables name and cmap are read:
// the names its file is found by again for the build (fontconfig), and the letters it has.
const KeyboardFonts = (() => {
    // --- a font of DGX: {name, size (its y_advance), glyphs: code point → {w, h, xAdvance, xOffset, yOffset, bits},
    // depth (the bits a pixel: 1, or 2 or 4 of soft edges; bits has the level of each pixel), missingAdvance (a code point it has no glyph of advances by the first glyph of the font)}

    // how many bits a pixel each model of bitmaps has
    const Depths = { DGX_FONT_BITMAP_LINES: 1, DGX_FONT_BITMAP_STREAM: 1, DGX_FONT_BITMAP_DEPTH2: 2, DGX_FONT_BITMAP_DEPTH4: 4 };
    // the alpha of each level of soft edges: soft_alpha2 and soft_alpha4 of font.c
    const SoftAlpha = { 2: [0, 120, 193, 255], 4: [0, 39, 64, 84, 102, 120, 136, 151, 165, 179, 193, 206, 219, 231, 243, 255] };

    const stripComments = s => s.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/[^\n]*/g, '');

    // the C of font2c: its bitmaps, glyphs, ranges and the fields of the font. A glyph and a range have offsets, into the
    // bitmaps and the glyphs (DGX 0.12.1), or pointers (before); the font is a constant (DGX 0.12) or what a function gives
    // (before); font2c -n writes the name of the font before those of its arrays
    function fromC(text) {
        const bitmaps = /bitmaps\[\]\s*=\s*\{([\s\S]*?)\};/.exec(text);
        if (!bitmaps) throw new Error('no bitmaps[]: not a font of font2c');
        const bytes = Uint8Array.from(stripComments(bitmaps[1]).match(/0x[0-9a-fA-F]+/g) || [], h => parseInt(h, 16));
        const glyphs = /glyph_t\s+\w*glyphs\[\]\s*=\s*\{([\s\S]*?)\};/.exec(text);
        if (!glyphs) throw new Error('no glyphs[]: not a font of font2c');
        const list = [...stripComments(glyphs[1]).matchAll(/\{\s*(?:\{\s*(?:\.bitmap\s*=\s*)?\w*bitmaps\s*\+\s*(\d+)\s*\}|(\d+))\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*(?:,\s*\d+\s*)?\}/g)]
            .map(m => [m[1] || m[2], ...m.slice(3)].map(Number));
        const ranges = /glyph_array_t\s+\w*glyph_ranges\[\]\s*=\s*\{([\s\S]*?)\};/.exec(text);
        if (!ranges) throw new Error('no glyph_ranges[]: not a font of font2c');
        const spans = [...stripComments(ranges[1]).matchAll(/\{\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*(?:\w*glyphs\s*\+\s*)?(\d+)\s*\}/g)]
            .map(m => [Number(m[1]), Number(m[2]), Number(m[3])]).filter(([, number]) => number); // the last one, of none, ends them
        if (!list.length || !spans.length) throw new Error('its glyphs are not written as font2c of DGX writes them');
        const head = /const\s+dgx_font_t\s+(\w+)\s*=\s*\{/.exec(text) || /dgx_font_t\s*\*\s*(\w+)\s*\(/.exec(text);
        if (!head) throw new Error('no font: neither a constant nor a function giving it');
        const tail = text.slice(head.index), field = (...names) => names.map(n => (new RegExp(`\\.${n}\\s*=\\s*([-\\w.]+)`).exec(tail) || [])[1]).find(v => v !== undefined);
        const type = field('f_type') || 'DGX_FONT_BITMAP_LINES';
        const depth = Depths[type];
        if (!depth) throw new Error(`${head[1]}: ${type}, not of bitmaps: the keyboard draws no label of it`);
        const stream = type === 'DGX_FONT_BITMAP_STREAM', map = new Map();
        for (const [first, number, k] of spans)
            for (let i = 0; i < number; ++i) {
                const g = list[k + i];
                if (!g) throw new Error(`${head[1]}: the range from ${first.toString(16)} goes past its glyphs`);
                const [at, w, h, xAdvance, xOffset, yOffset] = g, bits = new Uint8Array(w * h), pitch = (w * depth + 7) >> 3;
                for (let y = 0; y < h; ++y)
                    for (let x = 0; x < w; ++x) {
                        const bit = stream ? y * w + x : y * pitch * 8 + x * depth;
                        bits[y * w + x] = (bytes[at + (bit >> 3)] || 0) >> (8 - depth - (bit & 7)) & ((1 << depth) - 1);
                    }
                map.set(first + i, { w, h, xAdvance, xOffset, yOffset, bits });
            }
        const firstGlyph = spans.length ? list[spans[0][2]] : null;
        return { name: head[1], size: Number(field('y_advance', 'yAdvance')) || 0, depth, glyphs: map, missingAdvance: firstGlyph ? firstGlyph[3] : 0 };
    }

    // the JSON of dgx_ge_font.py: its glyphs as rows of '#' and '.'
    function fromJson(json) {
        if (!json || typeof json.glyphs !== 'object') throw new Error('not a font of dgx_ge_font.py');
        if (json.f_type && json.f_type !== 'DGX_FONT_BITMAP_LINES' && json.f_type !== 'DGX_FONT_BITMAP_STREAM') throw new Error(`${json.name}: ${json.f_type}, not of bitmaps`);
        const map = new Map();
        for (const [cp, g] of Object.entries(json.glyphs)) {
            const bits = new Uint8Array(g.w * g.h);
            (g.rows || []).forEach((row, y) => { for (let x = 0; x < g.w; ++x) bits[y * g.w + x] = row[x] === '#' ? 1 : 0; });
            map.set(Number(cp), { w: g.w, h: g.h, xAdvance: g.xAdvance, xOffset: g.xOffset, yOffset: g.yOffset, bits });
        }
        return { name: json.name || 'font', size: json.yAdvance || 0, depth: 1, glyphs: map, missingAdvance: json.first_advance || 0 };
    }

    // dgx_font_bounds(): the width (the advances), the top of its ink from the baseline and the height of it
    function bounds(font, text) {
        let width = 0, top = 0, bottom = 0, first = true;
        for (const ch of text) {
            const g = font.glyphs.get(ch.codePointAt(0));
            width += g ? g.xAdvance : font.missingAdvance;
            if (!g) continue;
            if (first || g.yOffset < top) top = g.yOffset;
            if (first || g.h + g.yOffset > bottom) bottom = g.h + g.yOffset;
            first = false;
        }
        return { width, top, height: bottom - top };
    }

    // a color of RGB565 mixed over another by a of 255, channel by channel: dgx_mix_color() of DGX
    const mix565 = (under, color, a) => [[11, 31], [5, 63], [0, 31]].reduce((out, [shift, mask]) =>
        out | Math.trunc(((under >> shift & mask) * (255 - a) + (color >> shift & mask) * a + 127) / 255) << shift, 0);

    // dgx_font_draw(): each glyph from x and its baseline y by its offsets, a run of pixels a rectangle; a font of one bit
    // in the color the context has, one of soft edges in ink over paper (#rrggbb), each level its color of the two
    // (DGX_FONT_BG)
    function draw(ctx, font, x, y, text, ink, paper) {
        const L = model(), table = font.depth > 1 && SoftAlpha[font.depth].map(a => L.hex565(mix565(L.rgb565(paper), L.rgb565(ink), a)));
        for (const ch of text) {
            const g = font.glyphs.get(ch.codePointAt(0));
            if (g)
                for (let by = 0; by < g.h; ++by)
                    for (let bx = 0; bx < g.w; ++bx) {
                        const level = g.bits[by * g.w + bx], run = bx;
                        if (!level) continue;
                        while (bx + 1 < g.w && g.bits[by * g.w + bx + 1] === level) ++bx;
                        if (table) ctx.fillStyle = table[level];
                        ctx.fillRect(x + g.xOffset + run, y + g.yOffset + by, bx - run + 1, 1);
                    }
            x += g ? g.xAdvance : font.missingAdvance;
        }
    }

    // what stands in the middle of a key up and down, its top from the baseline and its height: measure() of
    // dgx_di_keyboard.c, a capital H or, of a font without it, the tallest label of the layout from the baseline up
    function capital(font, layout) {
        const cap = bounds(font, 'H');
        if (cap.height) return cap;
        let highest = 0;
        for (const page of layout.pages)
            for (const row of page.rows)
                for (const key of row)
                    for (const shift of [false, true]) highest = Math.min(highest, bounds(font, model().label(key, shift) || '').top);
        return { top: highest, height: -highest };
    }

    // where the keyboard puts a label of a key: draw_key() of dgx_di_keyboard.c, its middle across, the capital in its
    // middle up and down
    function labelAt(font, rect, keyH, text, layout) {
        const cap = capital(font, layout), b = bounds(font, text);
        return { x: rect.x + Math.trunc(rect.w / 2) - Math.trunc(b.width / 2), y: rect.y + Math.trunc(keyH / 2) - cap.top - Math.trunc(cap.height / 2) };
    }

    // --- a font file: its names and the letters it has

    function sfnt(buffer, postscript) {
        const v = new DataView(buffer), tag = o => String.fromCharCode(v.getUint8(o), v.getUint8(o + 1), v.getUint8(o + 2), v.getUint8(o + 3));
        if (buffer.byteLength < 12) throw new Error('not a font file');
        const faces = tag(0) === 'ttcf' ? Array.from({ length: v.getUint32(8) }, (_, i) => v.getUint32(12 + 4 * i)) : [0];
        const read = base => {
            if (v.getUint32(base) !== 0x00010000 && tag(base) !== 'OTTO' && tag(base) !== 'true') throw new Error('not a font file of TrueType or OpenType');
            const tables = {};
            for (let i = 0; i < v.getUint16(base + 4); ++i) {
                const r = base + 12 + 16 * i;
                tables[tag(r)] = v.getUint32(r + 8);
            }
            return { names: names(v, tables.name), has: coverage(v, tables.cmap) };
        };
        const all = faces.map(read);
        return (postscript && all.find(f => f.names.postscript === postscript)) || all[0];
    }

    // the table name: the family and style as fontconfig names a face (the typographic ones where they are), the full
    // and the PostScript names; a record of Windows in English first, then any of Windows or Unicode, then of a Mac
    function names(v, at) {
        const out = {}, rank = {}, ids = { 1: 'family', 2: 'style', 4: 'full', 6: 'postscript', 16: 'typoFamily', 17: 'typoStyle' };
        if (at === undefined) return out;
        const count = v.getUint16(at + 2), strings = at + v.getUint16(at + 4);
        for (let i = 0; i < count; ++i) {
            const r = at + 6 + 12 * i, platform = v.getUint16(r), language = v.getUint16(r + 4), key = ids[v.getUint16(r + 6)];
            const length = v.getUint16(r + 8), from = strings + v.getUint16(r + 10);
            const score = platform === 3 ? (language === 0x409 ? 3 : 2) : platform === 0 ? 2 : platform === 1 && language === 0 ? 1 : 0;
            if (!key || !score || (rank[key] || 0) >= score) continue;
            let s = '';
            if (platform === 1) for (let k = 0; k < length; ++k) s += String.fromCharCode(v.getUint8(from + k));
            else for (let k = 0; k + 1 < length; k += 2) s += String.fromCharCode(v.getUint16(from + k));
            out[key] = s, rank[key] = score;
        }
        return { family: out.typoFamily || out.family, style: out.typoStyle || out.style, full: out.full, postscript: out.postscript };
    }

    // the table cmap: whether a code point has a glyph (a subtable of format 12 or 4, of Unicode); null: not told
    function coverage(v, at) {
        if (at === undefined) return null;
        let best = null, bestRank = 0;
        for (let i = 0; i < v.getUint16(at + 2); ++i) {
            const r = at + 4 + 8 * i, platform = v.getUint16(r), encoding = v.getUint16(r + 2), sub = at + v.getUint32(r + 4), format = v.getUint16(sub);
            const unicode = platform === 0 || (platform === 3 && (encoding === 1 || encoding === 10));
            const rank = !unicode ? 0 : format === 12 ? 2 : format === 4 ? 1 : 0;
            if (rank > bestRank) best = { sub, format }, bestRank = rank;
        }
        if (!best) return null;
        const { sub, format } = best;
        if (format === 12) {
            const groups = [];
            for (let i = 0; i < v.getUint32(sub + 12); ++i) groups.push([v.getUint32(sub + 16 + 12 * i), v.getUint32(sub + 20 + 12 * i)]);
            return cp => groups.some(([a, b]) => cp >= a && cp <= b);
        }
        const segX2 = v.getUint16(sub + 6), ends = sub + 14, starts = ends + segX2 + 2, deltas = starts + segX2, offsets = deltas + segX2;
        return cp => {
            if (cp > 0xffff) return false;
            for (let s = 0; s < segX2; s += 2) {
                if (cp > v.getUint16(ends + s)) continue;
                const start = v.getUint16(starts + s), ro = v.getUint16(offsets + s);
                if (cp < start) return false;
                if (!ro) return ((cp + v.getInt16(deltas + s)) & 0xffff) !== 0;
                return v.getUint16(offsets + s + ro + 2 * (cp - start)) !== 0;
            }
            return false;
        };
    }

    // --- what a layout's labels want of a font

    // the model of a layout: the page's, or Node's
    const model = () => typeof KeyboardLayout === 'object' ? KeyboardLayout : require('./Layout.js');

    // the keys whose labels (with shift and without) have letters the font has not: [{page, row, key, chars}]
    function lacking(layout, has) {
        const out = [];
        layout.pages.forEach((page, p) => page.rows.forEach((row, r) => row.forEach((key, k) => {
            const chars = new Set();
            for (const shift of [false, true]) {
                const text = model().label(key, shift);
                if (text) for (const ch of text) if (!has(ch.codePointAt(0))) chars.add(ch);
            }
            if (chars.size) out.push({ page: p, row: r, key: k, chars: [...chars] });
        })));
        return out;
    }

    // every letter the labels of a layout have past ASCII, sorted: what a font of it must have beside ASCII
    function letters(layout) {
        const found = new Set();
        for (const page of layout.pages)
            for (const row of page.rows)
                for (const key of row)
                    for (const shift of [false, true]) {
                        const text = model().label(key, shift);
                        if (text) for (const ch of text) if (ch.codePointAt(0) > 0x7e) found.add(ch);
                    }
        return [...found].sort((a, b) => a.codePointAt(0) - b.codePointAt(0)).join('');
    }

    return { SoftAlpha, fromC, fromJson, bounds, draw, capital, labelAt, sfnt, lacking, letters };
})();

if (typeof module === 'object') module.exports = KeyboardFonts;
