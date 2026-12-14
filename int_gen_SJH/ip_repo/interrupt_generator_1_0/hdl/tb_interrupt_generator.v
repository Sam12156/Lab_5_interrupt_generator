`timescale 1ns / 1ps


module tb_interrupt_generator;

    // 50 MHz clock -> 20 ns period
    localparam CLK_PERIOD = 20;

    reg  sys_clk = 1'b0;
    reg  sys_rst = 1'b0;
    reg  int_en  = 1'b0;
    reg  int_clr = 1'b0;
    reg  sig_in  = 1'b0;
    wire int_out;

    reg [3:0] test_case = 4'd0;   // 0 = reset, 1/2/3 = test number
    integer   errors    = 0;
    integer   i;

    interrupt_generator dut (
        .sys_clk (sys_clk),
        .sys_rst (sys_rst),
        .int_en  (int_en),
        .int_clr (int_clr),
        .sig_in  (sig_in),
        .int_out (int_out)
    );

    always #(CLK_PERIOD/2) sys_clk = ~sys_clk;

    // Inputs change on the falling edge so they are stable at the rising edge.
    task wait_clocks(input integer n);
        integer k;
        begin
            for (k = 0; k < n; k = k + 1)
                @(negedge sys_clk);
        end
    endtask

    task check(input expected, input [8*80-1:0] msg);
        begin
            if (int_out !== expected) begin
                $display("[%0t] FAIL: %0s (int_out = %b, expected %b)",
                         $time, msg, int_out, expected);
                errors = errors + 1;
            end
        end
    endtask

    // Pulse int_clr for exactly one clock, like INT_CLR_REG does
    task pulse_clear;
        begin
            int_clr = 1'b1;
            wait_clocks(1);
            int_clr = 1'b0;
        end
    endtask

    initial begin
        $timeformat(-9, 0, " ns", 0);   // print %t in ns
        // ---------------- Reset: 5 consecutive clock cycles ----------------
        test_case = 4'd0;
        @(negedge sys_clk);
        sys_rst = 1'b1;
        wait_clocks(5);
        sys_rst = 1'b0;
        check(1'b0, "int_out not cleared by reset");
        wait_clocks(3);

        // ---------------- Test 1: event with int_en = 1 --------------------
        $display("[%0t] Test 1: sig_in high 5 clocks, int_en = 1", $time);
        test_case = 4'd1;
        int_en    = 1'b1;
        wait_clocks(2);

        sig_in = 1'b1;                 // rising edge = one event
        wait_clocks(1);
        check(1'b1, "Test 1: int_out did not assert on event");
        wait_clocks(1);
        pulse_clear;                   
        for (i = 0; i < 2; i = i + 1) begin
            check(1'b0, "Test 1: int_out re-asserted, more than one event detected");
            wait_clocks(1);
        end
        sig_in = 1'b0;
        wait_clocks(3);
        check(1'b0, "Test 1: int_out high after sig_in released");
        int_en = 1'b0;
        wait_clocks(3);

        // ---------------- Test 2: event with int_en = 0 --------------------
        $display("[%0t] Test 2: sig_in high 5 clocks, int_en = 0", $time);
        test_case = 4'd2;
        int_en    = 1'b0;
        wait_clocks(2);
        sig_in = 1'b1;
        for (i = 0; i < 5; i = i + 1) begin
            wait_clocks(1);
            check(1'b0, "Test 2: int_out asserted while int_en = 0");
        end
        sig_in = 1'b0;
        wait_clocks(3);
        check(1'b0, "Test 2: int_out asserted while int_en = 0");
        wait_clocks(3);

        // ---------------- Test 3: int_out held until int_clr ---------------
        $display("[%0t] Test 3: int_out stays high until int_clr", $time);
        test_case = 4'd3;
        int_en    = 1'b1;
        wait_clocks(2);
        sig_in = 1'b1;                 // short event
        wait_clocks(1);
        sig_in = 1'b0;
        check(1'b1, "Test 3: int_out did not assert on event");
        for (i = 0; i < 15; i = i + 1) begin   // no clear -> must stay high
            wait_clocks(1);
            check(1'b1, "Test 3: int_out dropped before int_clr");
        end
        pulse_clear;
        check(1'b0, "Test 3: int_out not cleared by int_clr");
        wait_clocks(5);
        check(1'b0, "Test 3: int_out re-asserted after clear");

        // ---------------- Summary -------------------------------------------
        if (errors == 0)
            $display("ALL TESTS PASSED");
        else
            $display("%0d ERROR(S) FOUND", errors);
        $finish;
    end

endmodule
