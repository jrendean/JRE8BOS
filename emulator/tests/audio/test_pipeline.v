// Independent stimulus and observation for the pinned VERA audio pipeline.
`timescale 1ns/1ps
module test_pipeline;
`ifdef R48_TRACE
    localparam NOISE_HIGH=22;
`else
    localparam NOISE_HIGH=26;
`endif
    reg clk=0,rst=1,attr_write=0,fifo_write=0,fifo_reset=0;
    reg [5:0] attr_addr=0;
    reg [7:0] attr_data=0,fifo_data=0,rate=128,control=0;
    wire full,empty,almost_empty,lrck,bck,data;
    reg signed [23:0] captured_left=0,captured_right=0;
    integer samples=0,cycle,aw,cw,rw,fw,av,cv,rv,fv,burst,channel,file;
    reg [2047:0] trace_path;
    always #20 clk=~clk;
    audio dut(.rst(rst),.clk(clk),.attr_addr(attr_addr),.attr_wrdata(attr_data),.attr_write(attr_write),
        .sample_rate(rate),.mode_stereo(control[4]),.mode_16bit(control[5]),.volume(control[3:0]),
        .fifo_reset(fifo_reset),.fifo_wrdata(fifo_data),.fifo_write(fifo_write),
        .fifo_full(full),.fifo_almost_empty(almost_empty),.fifo_empty(empty),
        .i2s_lrck(lrck),.i2s_bck(bck),.i2s_data(data));
    always @(posedge clk) if(!rst && dut.next_sample) begin
        captured_left<=dut.left_data; captured_right<=dut.right_data; samples<=samples+1;
    end
    initial begin
        if(!$value$plusargs("trace=%s",trace_path)) trace_path="pipeline.csv";
        file=$fopen(trace_path,"w"); if(!file) $fatal(1,"Cannot open trace");
        repeat(3) begin @(posedge clk); #1; end
        for(cycle=1;cycle<=4096;cycle=cycle+1) begin
            @(negedge clk); rst=0;
            aw=(cycle<=64 || cycle%137==0);
            attr_addr=cycle<=64?cycle-1:(cycle/137)%64;
            channel=attr_addr/4;
            case(attr_addr%4)
                0,1: av=255;
                2: av=channel%2?191:127;
                3: av=(channel%4)*64+31;
            endcase
            if(cycle>64) av=(cycle/137)*29;
`ifdef R48_TRACE
            // Set each channel's volume to channel*4+phase during the idle
            // interval preceding the next PSG frame: four frames cover 0..63.
            aw=0;
            if(cycle<=64) begin aw=1;attr_addr=cycle-1;end
            else if(cycle%512>=200 && cycle%512<264) begin aw=1;attr_addr=cycle%512-200;end
            else if(cycle%137==0) begin
                aw=1;attr_addr=(cycle/137)%64;
                if(attr_addr%4==2) attr_addr=attr_addr+1;
            end
            channel=attr_addr/4;
            case(attr_addr%4)
                0,1: av=255;
                2: av=(channel%2?128:64)+channel*4+((cycle/512+1)%4);
                3: av=(channel%4)*64+((cycle/512*7+channel)%64);
            endcase
            attr_write=aw;attr_data=av;
`endif
            attr_write=aw; attr_data=av;
            cw=(cycle==1 || cycle%400==0 || cycle==1001 || cycle==3001);
            cv=control;
            if(cycle==1) cv=15;
            if(cycle%400==0) cv=15+((cycle/400)%4)*16;
            if(cycle==1001 || cycle==3001) cv=cv|128;
            control=cv&63; fifo_reset=cw && ((cv&128)!=0);
            rw=(cycle==1 || cycle%350==0);
            rv=cycle==1?128:(cycle/350)*37;
            if(rw) rate=rv;
            burst=(cycle/512)%6;
            fw=(cycle%512>=500 && cycle%512<500+burst) || (cycle>512 && cycle%1024>=3 && cycle%1024<8);
            fv=cycle*73+17; fifo_write=fw; fifo_data=fv;
            @(posedge clk); #1;
            $fwrite(file,"%0d %0d %0d %0d %0d %0d %0d %0d %0d %0d ",
                cycle,aw,attr_addr,attr_data,cw,cv,rw,rate,fw,fifo_data);
            $fwrite(file,"%0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d ",
                dut.psg.lfsr_r,dut.psg.noise_value_r,dut.psg.state_r,dut.psg.cur_channel_r,
                dut.psg.cur_channel_byte_r,dut.psg.cur_channel_attr_r,dut.psg.attr_rddata,
                dut.psg.cur_working_data[16:0],dut.psg.cur_working_data[NOISE_HIGH:17],
                dut.psg.working_data_wren_r,dut.psg.working_data_wridx_r);
            $fwrite(file,"%0d %0d %0d %0d %0d %0d %0d %0d ",
                dut.psg.working_data_ram.mem[0][16:0],dut.psg.working_data_ram.mem[0][NOISE_HIGH:17],
                dut.psg.working_data_ram.mem[15][16:0],dut.psg.working_data_ram.mem[15][NOISE_HIGH:17],
                dut.psg.left_accum_r,dut.psg.right_accum_r,dut.psg.left_sample_r,dut.psg.right_sample_r);
            $fwrite(file,"%0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d\n",
                dut.pcm.state_r,dut.pcm.left_sample_r,dut.pcm.right_sample_r,
                dut.pcm.left_output_r,dut.pcm.right_output_r,dut.pcm.left_scaled_r,dut.pcm.right_scaled_r,
                dut.pcm.sr_accum_r,cycle<513?0:dut.pcm.sr_accum7_r,dut.pcm.next_sample_r,
                dut.pcm.audio_fifo.rdidx_r,dut.pcm.audio_fifo.fifo_count,dut.pcm.fifo_rddata,
                captured_left,captured_right,samples,empty);
        end
        $fclose(file); $display("PASS: generated 4096 clocks of pinned VERA audio pipeline evidence"); $finish;
    end
endmodule
