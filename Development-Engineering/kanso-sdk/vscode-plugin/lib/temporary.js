'use strict';
// A folder that lasts for one operation. It is in /dev/shm when there is one,
// as in kpac-sign.sh: tmpfs keeps the large icon attributes ext4 refuses.

const fs = require('fs');
const os = require('os');
const path = require('path');

async function withFolder(prefix, work) {
	const parent = fs.existsSync('/dev/shm') ? '/dev/shm' : os.tmpdir();
	const folder = fs.mkdtempSync(path.join(parent, prefix));
	try {
		return await work(folder);
	} finally {
		fs.rmSync(folder, { recursive: true, force: true });
	}
}

module.exports = { withFolder };
