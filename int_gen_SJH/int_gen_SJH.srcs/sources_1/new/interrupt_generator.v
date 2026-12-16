`timescale 1ns / 1ps


module interrupt_generator (
    input  wire sys_clk,   // 50 MHz 
    input  wire sys_rst,   // active-high reset
    input  wire int_en,    // interrupt enable
    input  wire int_clr,   // interrupt clear 
    input  wire sig_in,    // event input
    output reg  int_out    // interrupt output
);

    // Previous value of sig_in
    reg sig_in_d;

    wire sig_in_rise = sig_in & ~sig_in_d;

    always @(posedge sys_clk) begin
        if (sys_rst)
            sig_in_d <= 1'b0;
        else
            sig_in_d <= sig_in;
    end

    always @(posedge sys_clk) begin
        if (sys_rst)
            int_out <= 1'b0;              // reset 
        else if (sig_in_rise && int_en)
            int_out <= 1'b1;              // set
        else if (int_clr)
            int_out <= 1'b0;              // clear
    end

endmodule
