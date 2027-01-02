// Locate either the unified release or the original per-family regression guest.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
module.exports = function fixture(build, family) {
    const [old, entry, draw] = {
        hypnoc: ['hypnoc-forest', 'mod.wasm', 'draw_mist'],
        silver: ['mhfz-em140', 'shiginryu.wasm', 'draw_silver'],
        frost: ['mhfz-em150', 'toa.wasm', 'draw_frost'],
    }[family];
    const root = path.join(build, 'runtime_mods');
    const unified = fs.existsSync(path.join(root, 'mhfz-em140', 'fz-monters.wasm'));
    const asset = name => fs.readFileSync(path.join(root, unified ? 'mhfz-em140' : old, name));
    const wasm = asset(unified ? 'fz-monters.wasm' : entry);
    const frame = unified ? 'draw_combat' : draw;
    function atlas(w, h, bytes) {
        assert.equal(bytes.length, 4*w*h);
        if (!unified) {
            const side = family === 'hypnoc' ? 256 : 1024;
            assert.deepEqual([w,h], [side,side]);
            if (family !== 'hypnoc') assert(bytes.equals(asset(family+'.rgba')));
            return bytes;
        }
        assert.deepEqual([w,h], [1024,2048]);
        const silver = Buffer.from(bytes.subarray(0,4194304));
        const mist = Buffer.alloc(4*256*256);
        for (let y=0;y<256;y++) {
            const start = 4*((768+y)*1024+512);
            silver.copy(mist, y*1024, start, start+1024);
            silver.fill(0, start, start+1024);
        }
        assert(silver.equals(asset('silver.rgba')));
        assert(bytes.subarray(4194304).equals(asset('frost.rgba')));
        return mist;
    }
    return {asset, unified, wasm, frame, atlas};
};
