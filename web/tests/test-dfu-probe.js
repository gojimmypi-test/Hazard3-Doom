"use strict";

(() => {
    const results = document.getElementById("results");
    let passed = 0;
    let failed = 0;

    function check(label, test) {
        try {
            test();
            passed++;
            results.textContent += "PASS " + label + "\n";
        } catch (error) {
            failed++;
            results.textContent += "FAIL " + label + ": " + error.message + "\n";
        }
    }

    function equal(actual, expected) {
        if (actual !== expected) throw new Error("Expected " + expected + ", got " + actual);
    }

    function throws(fn, pattern) {
        try {
            fn();
        } catch (error) {
            if (pattern.test(error.message)) return;
            throw error;
        }
        throw new Error("Expected an exception");
    }

    const device = {
        vendorId: 0x1d50, productId: 0x614b, productName: "ULX4M-LS FPGA (DFU)",
        configurations: [{configurationValue: 1, interfaces: [{interfaceNumber: 0, alternates: [
            {interfaceClass: 0xfe, interfaceSubclass: 1, interfaceProtocol: 2, alternateSetting: 0},
            {interfaceClass: 0xfe, interfaceSubclass: 1, interfaceProtocol: 1, alternateSetting: 1}
        ]}]}]
    };
    check("Exclude runtime DFU interface", () => equal(describeDfu(device).interfaces.length, 1));
    check("Recognize DFU alternate 0", () => equal(describeDfu(device).interfaces[0].alternate, 0));
    check("Reject wrong USB VID/PID", () => throws(() => describeDfu({...device, productId: 0}), /VID\/PID/));
    check("Reject missing DFU interface", () => throws(() => describeDfu({...device, configurations: []}), /No DFU-mode/));
    for (const signature of ["FWTN", "FWTF", "FAIL"]) {
        const data = new DataView(new ArrayBuffer(24));
        for (let i = 0; i < 4; i++) data.setUint8(i, signature.charCodeAt(i));
        check("Profile " + signature, () => {
            if (signature === "FAIL") throws(() => describeGateMateProfile(data), /Unrecognized/);
            else equal(describeGateMateProfile(data), signature);
        });
    }
    check("Reject short profile response", () => throws(() => describeGateMateProfile(new DataView(new ArrayBuffer(4))), /length/));

    const summary = document.getElementById("summary");
    summary.textContent = passed + " passed, " + failed + " failed";
    summary.dataset.status = failed ? "fail" : "pass";
    document.title = (failed ? "FAIL" : "PASS") + " - USB DFU tests";
})();
