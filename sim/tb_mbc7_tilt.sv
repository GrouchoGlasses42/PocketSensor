`timescale 1ns/1ps
// Checks mbc7_tilt against real arithmetic across the sensitivity range.
module tb;
reg clk = 0; always #5 clk = ~clk;
reg valid = 0, ix = 0, iy = 0, sw = 0; reg [11:0] tx = 12'h3C0, ty = 12'h3C0; reg [8:0] pc = 100;
wire [15:0] ax, ay;
mbc7_tilt dut (.clk(clk), .valid(valid), .tilt_x(tx), .tilt_y(ty), .inv_x(ix), .inv_y(iy), .swap(sw), .percent(pc), .accel_x(ax), .accel_y(ay));
integer fails = 0, n = 0, i, k; real want, tol;
task chk(input [15:0] got, input [11:0] t, input inv); begin
    want = ($itor(t) - 960.0) * (pc ? pc : 100) * 41.0 / 8192.0; if (inv) want = -want;
    n = n + 1;
    if ($itor(got) - 33232.0 - want > 0.51 || $itor(got) - 33232.0 - want < -0.51) begin
        fails = fails + 1; if (fails < 6) $display("FAIL pc=%0d t=%h inv=%b got %h want %f", pc, t, inv, got, want);
    end
end endtask
initial begin
    repeat (5) @(posedge clk);
    if (ax != 16'h81D0 || ay != 16'h81D0) begin fails = fails + 1; $display("FAIL idle"); end
    valid = 1; repeat (5) @(posedge clk); #1
    if (ax != 16'h81D0 || ay != 16'h81D0) begin fails = fails + 1; $display("FAIL level"); end
    for (i = 0; i <= 400; i = i + 5) for (k = 0; k < 600; k = k + 1) begin
        @(negedge clk); pc = i; tx = $random; ty = $random; {ix, iy, sw} = $random;
        repeat (3) @(posedge clk); #1 chk(ax, sw ? ty : tx, ix); chk(ay, sw ? tx : ty, iy);
    end
    // one g (E4h counts) at 100% is one g on the real cartridge (~70h)
    @(negedge clk); pc = 100; {ix, iy, sw} = 0; tx = 12'h3C0 + 12'hE4; repeat (3) @(posedge clk); #1
    $display("1 g at 100%% = %h (real cartridge about 70)", ax - 16'h81D0);
    $display("DONE checks=%0d fails=%0d", n, fails); $finish;
end
endmodule
