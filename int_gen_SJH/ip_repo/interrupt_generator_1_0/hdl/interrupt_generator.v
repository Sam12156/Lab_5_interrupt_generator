`timescale 1ns / 1ps


module interrupt_generator (
    input  wire sys_clk,   // 50 MHz system clock from the PS
    input  wire sys_rst,   // active-high reset (~AXI_RESETN | sw_rst)
    input  wire int_en,    // interrupt enable (INT_EN_REG)
    input  wire int_clr,   // interrupt clear (INT_CLR_REG)
    input  wire sig_in,    // event input, rising edge = new event
    output reg  int_out    // level-triggered interrupt output
);

    // Previous value of sig_in, used for rising-edge detection
    reg sig_in_d;

    wire sig_in_rise = sig_in & ~sig_in_d;

    // Edge-detect register
    always @(posedge sys_clk) begin
        if (sys_rst)
            sig_in_d <= 1'b0;
        else
            sig_in_d <= sig_in;
    end

    // Interrupt output register
    always @(posedge sys_clk) begin
        if (sys_rst)
            int_out <= 1'b0;              // reset clears the interrupt
        else if (sig_in_rise && int_en)
            int_out <= 1'b1;              // valid event while enabled -> set
        else if (int_clr)
            int_out <= 1'b0;              // software clear
        // otherwise hold the current level
    end

endmodule
