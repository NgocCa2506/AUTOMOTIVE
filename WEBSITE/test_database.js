// [TEST ONLY] node test of the pure helpers of database.js (phase 9). Run: node test_database.js
global.supabase = { createClient: () => ({}) };
global.document = undefined;
const { normalizeVersion, parseOtaFileName, firmwareRowFields } = require('./database.js');
let pass = 0, fail = 0;
function check(c, m) { if (c) { pass++; console.log('  [PASS] ' + m); } else { fail++; console.log('  [FAIL] ' + m); } }
console.log('== WEBSITE database.js helpers ==');
check(normalizeVersion('1.0.1') === '1.0.1' && normalizeVersion('v2.3.4') === '2.3.4' && normalizeVersion('mcu1-1.2.3') === '1.2.3', 'versions: x.y.z, vX.Y.Z, mcuN-x.y.z');
check(normalizeVersion('1.0') === null && normalizeVersion('1.0.256') === null && normalizeVersion('a.b.c') === null && normalizeVersion('') === null, 'bad versions rejected');
check(normalizeVersion('01.002.3') === '1.2.3', 'leading zeros removed');
let p = parseOtaFileName('ota_mcu3_v1.4.2.bin');
check(p.ecu === 3 && p.version === '1.4.2', 'file name ota_mcu3_v1.4.2.bin');
check(parseOtaFileName('firmware_v1.0.0.bin').ecu === 0, 'other names: no ECU');
let f = firmwareRowFields('ota_mcu2_v1.0.1.bin', '0', '');
check(!f.error && f.ecu === 2 && f.version === '1.0.1', 'everything from the file name');
f = firmwareRowFields('app.bin', '1', '2.0.0');
check(!f.error && f.ecu === 1 && f.version === '2.0.0', 'form fields for another name');
check(firmwareRowFields('app.bin', '0', '1.0.0').error !== null, 'no ECU -> error');
check(firmwareRowFields('app.bin', '1', '1.0').error !== null, 'bad version -> error');
check(firmwareRowFields('ota_mcu2_v1.0.1.bin', '1', '').error !== null, 'file of MCU2 uploaded as MCU1 -> error');
check(firmwareRowFields('ota_mcu2_v1.0.1.bin', '2', '1.0.2').error !== null, 'version differs from the file name -> error');
check(firmwareRowFields('ota_mcu2_v1.0.1.elf', '2', '1.0.1').error !== null, 'not a .bin -> error');
console.log(`WEBSITE-HELPERS: ${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
