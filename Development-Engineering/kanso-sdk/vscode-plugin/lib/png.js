'use strict';
// QEMU's screendump writes a binary PPM (P6, 8 bits per channel). The store
// wants a PNG, and a PNG is this small: a header, the rows, and an end mark.

const zlib = require('zlib');

const SIGNATURE = Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]);
const BYTES_PER_PIXEL = 3;

const CRC_TABLE = Array.from({ length: 256 }, (_, byte) => {
	let value = byte;
	for (let bit = 0; bit < 8; bit++)
		value = value & 1 ? 0xedb88320 ^ (value >>> 1) : value >>> 1;
	return value >>> 0;
});

/** CRC-32 as PNG defines it: polynomial 0xedb88320, start and end inverted. */
function crc32(data) {
	let crc = 0xffffffff;
	for (const byte of data)
		crc = CRC_TABLE[(crc ^ byte) & 0xff] ^ (crc >>> 8);
	return (crc ^ 0xffffffff) >>> 0;
}

function chunk(type, data) {
	const body = Buffer.concat([Buffer.from(type, 'latin1'), data]);
	const length = Buffer.alloc(4);
	length.writeUInt32BE(data.length);
	const crc = Buffer.alloc(4);
	crc.writeUInt32BE(crc32(body));
	return Buffer.concat([length, body, crc]);
}

function ppmToPng(ppm) {
	const header = /^P6\s+(?:#[^\n]*\n\s*)*(\d+)\s+(\d+)\s+255\s/.exec(
		ppm.subarray(0, 256).toString('latin1'));
	if (!header)
		throw new Error('not a binary PPM picture');
	const [width, height] = [Number(header[1]), Number(header[2])];
	const rowBytes = width * BYTES_PER_PIXEL;
	const start = header[0].length;
	if (ppm.length < start + rowBytes * height)
		throw new Error('the PPM picture is cut off');
	// Each row starts with its filter type. 0 is no filter.
	const rows = Buffer.alloc((rowBytes + 1) * height);
	for (let y = 0; y < height; y++) {
		const from = start + y * rowBytes;
		ppm.copy(rows, y * (rowBytes + 1) + 1, from, from + rowBytes);
	}
	const size = Buffer.alloc(13);
	size.writeUInt32BE(width, 0);
	size.writeUInt32BE(height, 4);
	size[8] = 8; // bits per channel
	size[9] = 2; // red, green, blue
	return Buffer.concat([SIGNATURE, chunk('IHDR', size),
		chunk('IDAT', zlib.deflateSync(rows)), chunk('IEND', Buffer.alloc(0))]);
}

module.exports = { ppmToPng, crc32 };
