// SPDX-License-Identifier: Apache-2.0
`timescale 1ns/1ps
`default_nettype none
module tb;
    reg clk = 0;
    always #20 clk = ~clk;
    reg config_rst_n = 1;
    wire [7:0] good_n, bad_n;
    hazard3_smoke #(.DELAY_UPPER(20'h1)) good
        (.clk(clk), .config_rst_n(config_rst_n), .led_n(good_n));
    hazard3_smoke #(.DELAY_UPPER(20'h1), .EXPECTED_SUM(12'h047)) bad
        (.clk(clk), .config_rst_n(config_rst_n), .led_n(bad_n));
    integer count;
    reg [7:0] previous;
    task run;
        begin
            config_rst_n = 0;
            repeat (10) @(negedge clk);
            if (good_n !== 8'hff || bad_n !== 8'hff)
                $fatal(1, "Reset does not turn LEDs off");
            config_rst_n = 1;
            count = 0;
            previous = 0;
            while (count < 4) begin
                @(negedge clk);
                if ((~good_n) !== previous) begin
                    if ((~good_n) !== ((count % 2 == 0) ? 8'ha5 : 8'h5a))
                        $fatal(1, "Unexpected CPU LED witness: %h", ~good_n);
                    previous = ~good_n;
                    count = count + 1;
                end
            end
            if (bad_n !== ~8'he1)
                $fatal(1, "Negative arithmetic check did not latch E1");
            repeat (20) @(negedge clk);
            if (bad_n !== ~8'he1) $fatal(1, "Failure is not sticky");
        end
    endtask
    initial begin
        #1;
        run();
        run();
        $display("PASS: actual Hazard3 execution, ALU/branch/store, reset and negative check");
        $finish;
    end
    initial begin
        repeat (300000) @(posedge clk);
        $fatal(1, "Timeout");
    end
endmodule
`default_nettype wire
