// SPDX-License-Identifier: Apache-2.0
// Isolated Hazard3 RV32I instruction execution witness. No external buses.
`default_nettype none
module hazard3_smoke #(
    parameter [19:0] DELAY_UPPER = 20'h00400,
    parameter [11:0] EXPECTED_SUM = 12'h046
)(
    input wire clk,
    input wire config_rst_n,
    output wire [7:0] led_n
);
    // Assert asynchronously, release synchronously after eight clocks.
    reg [7:0] reset_pipe = 0;
    always @(posedge clk or negedge config_rst_n)
        if (!config_rst_n) reset_pipe <= 0;
        else reset_pipe <= {reset_pipe[6:0], 1'b1};
    wire rst_n = &reset_pipe;

    wire [31:0] haddr, hwdata;
    wire hwrite;
    wire [1:0] htrans;
    wire [2:0] hsize;
    wire pwrup_req, unblock_out;
    reg [31:0] hrdata;
    reg write_pending, bad_pending;
    reg [7:0] leds;
    reg failed;

    hazard3_cpu_1port #(
        .RESET_VECTOR(32'h00000040), .MTVEC_INIT(32'h00000000),
        .EXTENSION_A(0), .EXTENSION_C(0), .EXTENSION_M(0),
        .RESET_REGFILE(1), .DEBUG_SUPPORT(0)
    ) cpu (
        .clk(clk), .clk_always_on(clk), .rst_n(rst_n),
        .pwrup_req(pwrup_req), .pwrup_ack(pwrup_req),
        .clk_en(), .unblock_out(unblock_out), .unblock_in(unblock_out),
        .haddr(haddr), .hwrite(hwrite), .htrans(htrans), .hsize(hsize),
        .hburst(), .hprot(), .hmastlock(), .hmaster(), .hexcl(),
        .hready(1'b1), .hresp(1'b0), .hexokay(1'b0),
        .hwdata(hwdata), .hrdata(hrdata),
        .fence_i_vld(), .fence_d_vld(), .fence_rdy(1'b1),
        .dbg_req_halt(1'b0), .dbg_req_halt_on_reset(1'b0),
        .dbg_req_resume(1'b0), .dbg_halted(), .dbg_running(),
        .dbg_data0_rdata(32'd0), .dbg_data0_wdata(), .dbg_data0_wen(),
        .dbg_instr_data(32'd0), .dbg_instr_data_vld(1'b0),
        .dbg_instr_data_rdy(), .dbg_instr_caught_exception(),
        .dbg_instr_caught_ebreak(), .dbg_sbus_addr(32'd0),
        .dbg_sbus_write(1'b0), .dbg_sbus_size(2'd0),
        .dbg_sbus_vld(1'b0), .dbg_sbus_rdy(), .dbg_sbus_err(),
        .dbg_sbus_wdata(32'd0), .dbg_sbus_rdata(),
        .mhartid_val(32'd0), .eco_version(4'd0),
        .irq(1'b0), .soft_irq(1'b0), .timer_irq(1'b0)
    );

    // Small logic ROM, not a configuration-initialized writable memory.
    // The program is stackless; reset vector and GPIO address match the SoC.
    function [31:0] rom_word;
        input [7:0] addr;
        begin
            case (addr)
            8'h00: rom_word = 32'h400082b7; // trap: lui x5, 0x40008
            8'h04: rom_word = 32'h0e100313; // addi x6, x0, 0xe1
            8'h08: rom_word = 32'h0062a023; // sw x6, 0(x5)
            8'h0c: rom_word = 32'h0000006f; // jal x0, 0
            8'h40: rom_word = 32'h01200093; // start: addi x1, x0, 0x12
            8'h44: rom_word = 32'h03400113; // addi x2, x0, 0x34
            8'h48: rom_word = 32'h002081b3; // add x3, x1, x2
            8'h4c: rom_word = {EXPECTED_SUM, 20'h00213}; // addi x4, x0, EXPECTED_SUM
            8'h50: rom_word = 32'hfa4198e3; // bne x3, x4, trap
            8'h54: rom_word = 32'h400082b7; // lui x5, 0x40008
            8'h58: rom_word = 32'h0a500313; // addi x6, x0, 0xa5
            8'h5c: rom_word = 32'h0062a023; // repeat: sw x6, 0(x5)
            8'h60: rom_word = {DELAY_UPPER, 12'h3b7}; // lui x7, DELAY_UPPER
            8'h64: rom_word = 32'hfff38393; // delay: addi x7, x7, -1
            8'h68: rom_word = 32'hfe039ee3; // bne x7, x0, delay
            8'h6c: rom_word = 32'h0ff34313; // xori x6, x6, 0xff
            8'h70: rom_word = 32'hfedff06f; // jal x0, repeat
                default: rom_word = 32'h00000013; // nop (prefetch padding)
            endcase
        end
    endfunction

    // AHB address phase is sampled at the edge; read data and write select
    // belong to the following data phase. Always ready, no external slave.
    // Unexpected accesses latch an irrevocable E1 witness until reset.
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            hrdata <= 0;
            write_pending <= 0;
            bad_pending <= 0;
            leds <= 0;
            failed <= 0;
        end else begin
            write_pending <= htrans[1] && hwrite &&
                             haddr == 32'h40008000 && hsize == 3'd2;
            bad_pending <= htrans[1] && (hwrite ?
                (haddr != 32'h40008000 || hsize != 3'd2) :
                (haddr[31:8] != 0 || haddr[1:0] != 0));
            if (htrans[1] && !hwrite)
                hrdata <= rom_word(haddr[7:0]);
            if (bad_pending) begin
                leds <= 8'he1;
                failed <= 1;
            end else if (write_pending && !failed) begin
                if (hwdata == 32'h000000a5 || hwdata == 32'h0000005a)
                    leds <= hwdata[7:0];
                else begin
                    leds <= 8'he1;
                    failed <= 1;
                end
            end
        end
    end
    assign led_n = ~leds;
endmodule

// The hardware wrapper deliberately uses only the reference clock and LEDs.
// No PLL, flash, USB, SD, SDRAM, CPU debug, or POR_EN connection.
module ulx5m_hazard3_smoke(
    input wire clk25,
    output wire [7:0] led_n
);
    wire clk, config_rst_n;
    CC_BUFG clock_buffer (.I(clk25), .O(clk));
    CC_USR_RSTN config_reset (.USR_RSTN(config_rst_n));
    hazard3_smoke witness (.clk(clk), .config_rst_n(config_rst_n), .led_n(led_n));
endmodule
`default_nettype wire
