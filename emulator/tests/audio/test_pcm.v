// Independent boundary checks against the externally supplied pinned VERA RTL.
// No RTL is copied into this fixture. See docs/AUDIO_RTL.md.
module test_pcm;
    reg clk=0,rst=1,next_sample=0,stereo=0,wide=0,write=0;
    reg [7:0] data=0;
    reg [3:0] volume=0;
    wire full,empty,almost_empty;
`ifdef R48_TRACE
    wire signed [15:0] left,right;
    localparam SCALE=1;
`else
    wire signed [22:0] left,right;
    localparam SCALE=128;
`endif
    integer mode,count,i,needed,expected_left,expected_right,remaining,cases=0,volume_file;
    reg [2047:0] volume_path;
    always #20 clk=~clk;
    pcm dut(.rst(rst),.clk(clk),.next_sample(next_sample),.sample_rate(8'd128),
        .mode_stereo(stereo),.mode_16bit(wide),.volume(volume),.fifo_reset(1'b0),
        .fifo_wrdata(data),.fifo_write(write),.fifo_full(full),
        .fifo_almost_empty(almost_empty),.fifo_empty(empty),.left_audio(left),.right_audio(right));
    task clock_edge;
        begin @(posedge clk); #1; end
    endtask
    initial begin
        for(mode=0;mode<4;mode=mode+1) for(count=0;count<=8;count=count+1) begin
            @(negedge clk); rst=1; write=0; next_sample=0;volume=15;
            stereo=mode[0]; wide=mode[1]; clock_edge; clock_edge;
            @(negedge clk); rst=0;
            for(i=0;i<count;i=i+1) begin
                @(negedge clk); write=1; data=8'h40+i; clock_edge;
            end
            @(negedge clk); write=0; next_sample=1; clock_edge;
            @(negedge clk); next_sample=0;
            repeat(20) clock_edge;
            needed=(wide?2:1)*(stereo?2:1);
            expected_left=0; expected_right=0;
            if(count>needed) begin
                expected_left=wide?16'h4140:16'h4000;
                expected_right=stereo?(wide?16'h4342:16'h4100):expected_left;
            end
            remaining=count>needed?count-needed:0;
            if(left!==expected_left*SCALE || right!==expected_right*SCALE ||
               dut.audio_fifo.fifo_count!==remaining) begin
                $display("FAIL mode=%0d bytes=%0d left=%0d right=%0d remaining=%0d",
                    mode,count,left,right,dut.audio_fifo.fifo_count); $fatal(1);
            end
            cases=cases+1;
        end
        $display("PASS: %0d pinned PCM FIFO boundary cases",cases);
`ifdef R48_TRACE
        if(!$value$plusargs("volumes=%s",volume_path)) $fatal(1,"missing volume trace path");
        volume_file=$fopen(volume_path,"w");if(!volume_file) $fatal(1,"cannot create volume trace");
        for(i=0;i<16;i=i+1) begin
            @(negedge clk);volume=i;
            force dut.left_output_r=-16'sd32768;force dut.right_output_r=16'sd32767;
            clock_edge;
            $fwrite(volume_file,"%0d %0d %0d %0d %0d\n",i,dut.left_scaled_r,dut.right_scaled_r,left,right);
            release dut.left_output_r;release dut.right_output_r;
        end
        $fclose(volume_file);$display("PASS: all 16 R48 PCM volume/scaling codes");
`endif
        $finish;
    end
endmodule
