"use strict";

const assert = require("node:assert/strict");
const {describeDfu, describeGateMateProfile} = require("../dfu-probe.js");

const device = {
    vendorId: 0x1d50, productId: 0x614b, productName: "ULX4M-LS FPGA (DFU)",
    configurations: [{configurationValue: 1, interfaces: [{interfaceNumber: 0, alternates: [
        {interfaceClass: 0xfe, interfaceSubclass: 1, interfaceProtocol: 2, alternateSetting: 0},
        {interfaceClass: 0xfe, interfaceSubclass: 1, interfaceProtocol: 1, alternateSetting: 1}
    ]}]}]
};
assert.equal(describeDfu(device).interfaces.length, 1);
assert.equal(describeDfu(device).interfaces[0].alternate, 0);
assert.throws(() => describeDfu({...device, productId: 0}), /VID\/PID/);
assert.throws(() => describeDfu({...device, configurations: []}), /No DFU-mode/);
for (const signature of ["FWTN", "FWTF", "FAIL"]) {
    const data = new DataView(new ArrayBuffer(24));
    for (let i = 0; i < 4; i++) data.setUint8(i, signature.charCodeAt(i));
    if (signature === "FAIL") assert.throws(() => describeGateMateProfile(data), /Unrecognized/);
    else assert.equal(describeGateMateProfile(data), signature);
}
assert.throws(() => describeGateMateProfile(new DataView(new ArrayBuffer(4))), /length/);
console.log("DFU descriptor and profile tests passed");
