const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');

const directory = path.join(__dirname, 'sample');
const width = 48;
const height = 48;

function makeFrame(index) {
    const stride = Math.ceil(width * 3 / 4) * 4;
    const bitmap = Buffer.alloc(54 + stride * height);
    bitmap.write('BM');
    bitmap.writeUInt32LE(bitmap.length, 2);
    bitmap.writeUInt32LE(54, 10);
    bitmap.writeUInt32LE(40, 14);
    bitmap.writeInt32LE(width, 18);
    bitmap.writeInt32LE(height, 22);
    bitmap.writeUInt16LE(1, 26);
    bitmap.writeUInt16LE(24, 28);
    bitmap.writeUInt32LE(stride * height, 34);

    for (let y = 0; y < height; y++) {
        for (let x = 0; x < width; x++) {
            const localX = x - 8 - index * 3;
            const body = localX >= 8 && localX < 24 && y >= 12 && y < 36;
            const sleeves = (localX >= 3 && localX < 8 || localX >= 24 && localX < 29) &&
                y >= 12 && y < 23 + index;
            if (!body && !sleeves) continue;

            const at = 54 + (height - y - 1) * stride + x * 3;
            bitmap[at] = 85 + index * 55;
            bitmap[at + 1] = y < 16 ? 195 : 140;
            bitmap[at + 2] = x % 4 === 0 ? 215 : 60;
        }
    }
    fs.writeFileSync(path.join(directory, 'frame-0' + (index + 1) + '.bmp'), bitmap);
}

function verifyGroup() {
    const group = fs.readFileSync(path.join(directory, 'test-garment.msp'));
    assert.equal(group.toString('ascii', 0, 4), 'PEAK');
    assert.equal(group[9], 8);
    assert.equal(group.readUInt32LE(24), 1);
    assert.equal(group.readUInt32LE(28), 3);

    const index = 16 + group.readUInt16LE(16);
    const frames = group.readUInt32LE(index);
    const frameIndex = index + 12;
    const data = group.readUInt32LE(4);
    assert.equal(frames, 3);
    assert.ok(frameIndex + frames * 16 <= data);
    const offsets = [];
    const payloads = [];
    for (let i = 0; i < frames; i++) {
        const at = frameIndex + i * 16;
        const frameStart = data + group.readUInt32LE(at);
        const frameSize = group.readUInt32LE(at + 4);
        assert.ok(frameSize > 20 && frameStart + frameSize <= group.length);
        assert.equal(group.toString('ascii', frameStart, frameStart + 2), 'GF');
        assert.equal(group.readUInt32LE(frameStart + 2), frameSize);
        offsets.push(group.readUInt16LE(at + 8));
        payloads.push(group.subarray(frameStart, frameStart + frameSize).toString('hex'));
    }
    assert.deepEqual(offsets.map(value => value - offsets[0]), [0, 3, 6]);
    assert.equal(new Set(payloads).size, 3);
    process.stdout.write('PASS: valid PEAK MSP, 1 animation, 3 distinct RLE frames, expected offsets, ' +
        group.length + ' bytes\n');
}

if (process.argv[2] === 'verify') {
    verifyGroup();
} else {
    fs.mkdirSync(directory, { recursive: true });
    for (let i = 0; i < 3; i++) makeFrame(i);
}
