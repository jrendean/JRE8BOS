// Pin the original renderers and arbiter; stimulus/RAM initialization is local.
`timescale 1ns/1ps
module test_graphics;
    reg clk=0,rst=1,start=0,frame_done=0,cpu=0;
    reg [16:0] cpu_addr=0;
    reg [8:0] line=0;
    reg [7:0] regs0[0:6],regs1[0:6];
    reg [31:0] attrs[0:255];
    reg [31:0] attr=0;
    reg [15:0] dest=0,sprites[0:1023];
    reg [7:0] layer0[0:1023],layer1[0:1023];
    wire [14:0] addr0,addr1,addrs;
    wire [31:0] bus0,bus1,buss;
    wire strobe0,strobe1,strobes,ack0,ack1,acks;
    wire [7:0] attr_idx;
    wire [9:0] widx0,widx1,sidx,sread;
    wire [7:0] wdata0,wdata1;
    wire [15:0] sdata;
    wire we0,we1,swe,irq;
    wire [3:0] collisions;
    reg enabled0=0,enabled1=0;
    integer c,cycle,i,j,x,w,h,low,high,trace,buffers;
    reg [31:0] value;
    reg [2047:0] trace_path,buffers_path;
    always #20 clk=~clk;
    vram_if arb(.clk(clk),.if0_addr(cpu_addr),.if0_wrdata(8'd0),.if0_rddata(),.if0_strobe(cpu),.if0_write(1'b0),
        .if1_addr(addr0),.if1_rddata(bus0),.if1_strobe(strobe0&&enabled0),.if1_ack(ack0),
        .if2_addr(addr1),.if2_rddata(bus1),.if2_strobe(strobe1&&enabled1),.if2_ack(ack1),
        .if3_addr(addrs),.if3_rddata(buss),.if3_strobe(strobes),.if3_ack(acks));
    layer_renderer l0(.rst(rst),.clk(clk),.line_idx(line),.line_render_start(start),
        .color_depth(regs0[0][1:0]),.bitmap_mode(regs0[0][2]),.attr_mode(regs0[0][3]),
        .tile_height(regs0[2][1]),.tile_width(regs0[2][0]),.map_height(regs0[0][7:6]),.map_width(regs0[0][5:4]),
        .map_baseaddr(regs0[1]),.tile_baseaddr({regs0[2][7:2],2'b0}),
        .hscroll({regs0[4][3:0],regs0[3]}),.vscroll({regs0[6][3:0],regs0[5]}),
        .bus_addr(addr0),.bus_rddata(bus0),.bus_strobe(strobe0),.bus_ack(ack0),
        .linebuf_wridx(widx0),.linebuf_wrdata(wdata0),.linebuf_wren(we0));
    layer_renderer l1(.rst(rst),.clk(clk),.line_idx(line),.line_render_start(start),
        .color_depth(regs1[0][1:0]),.bitmap_mode(regs1[0][2]),.attr_mode(regs1[0][3]),
        .tile_height(regs1[2][1]),.tile_width(regs1[2][0]),.map_height(regs1[0][7:6]),.map_width(regs1[0][5:4]),
        .map_baseaddr(regs1[1]),.tile_baseaddr({regs1[2][7:2],2'b0}),
        .hscroll({regs1[4][3:0],regs1[3]}),.vscroll({regs1[6][3:0],regs1[5]}),
        .bus_addr(addr1),.bus_rddata(bus1),.bus_strobe(strobe1),.bus_ack(ack1),
        .linebuf_wridx(widx1),.linebuf_wrdata(wdata1),.linebuf_wren(we1));
    sprite_renderer spr(.rst(rst),.clk(clk),.collisions(collisions),.sprcol_irq(irq),.line_idx(line),
        .line_render_start(start),.frame_done(frame_done),.bus_addr(addrs),.bus_rddata(buss),
        .bus_strobe(strobes),.bus_ack(acks),.sprite_idx(attr_idx),.sprite_attr(attr),
        .linebuf_rdidx(sread),.linebuf_rddata(dest),.linebuf_wridx(sidx),.linebuf_wrdata(sdata),.linebuf_wren(swe));
    always @(posedge clk) begin
        attr<=attrs[attr_idx]; dest<=sprites[sread];
        if(we0) layer0[widx0]<=wdata0;
        if(we1) layer1[widx1]<=wdata1;
        if(swe) sprites[sidx]<=sdata;
    end
    initial begin
        if(!$value$plusargs("trace=%s",trace_path)) trace_path="graphics.csv";
        if(!$value$plusargs("buffers=%s",buffers_path)) buffers_path="graphics.bin";
        trace=$fopen(trace_path,"w"); buffers=$fopen(buffers_path,"wb"); if(!trace||!buffers) $fatal(1);
        for(c=0;c<16;c=c+1) begin
            @(negedge clk); rst=1; start=0; cpu=0; frame_done=0; enabled0=0; enabled1=0;
            for(i=0;i<256;i=i+1) attrs[i]=0;
            for(i=0;i<1024;i=i+1) begin layer0[i]=0; layer1[i]=0; sprites[i]=0; end
            for(i=0;i<7;i=i+1) begin regs0[i]=0; regs1[i]=0; end
            repeat(3) begin @(posedge clk); #1; end
            @(negedge clk);
            line=(c*3)&7; enabled0=c!=0&&c!=4; enabled1=c>=8||c==4;
            regs0[0]=(c%8)|(c>=8?8:0)|((c%4)<<4)|(((c/4)%4)<<6);
            regs1[0]=((c+3)%8)|(c>=8?8:0)|(((c+1)%4)<<4)|(((c/4)%4)<<6);
            regs0[1]=8'h30; regs1[1]=8'h50; regs0[2]=8'h40|((c>>3)&1)|((c>>1)&2); regs1[2]=8'h80|(c&3);
            regs0[3]=c*11; regs0[4]=c%4; regs0[5]=c*7; regs0[6]=c%3;
            regs1[3]=c*9; regs1[4]=c%3; regs1[5]=c*13; regs1[6]=c%4;
            for(i=0;i<32768;i=i+1) begin
                value=c==0?32'h01010101:(i*32'h01234567)^(32'h89abcdef+c*32'h10101);
                if(i<16384) arb.main_ram.blk10[i]=value; else arb.main_ram.blk32[i-16384]=value;
            end
            for(i=0;i<12;i=i+1) begin
                x=c==0?(i<8?700:(i-8)*50):i*7;
                low=(8'h80+i*32)|((c==0||i%2)?32'h8000:0)|(x<<16);
                high=((c==0?1:i%3+1)<<18)|((1<<(i%4))<<20)|((i%16)<<24)|((c==0?3:i%4)<<28);
                if(c!=0) high=high|((i&1)<<16)|((i&2)<<16)|(((c/2)%4)<<30);
                attrs[i*2]=low; attrs[i*2+1]=high;
            end
            for(cycle=0;cycle<800;cycle=cycle+1) begin
                rst=0; start=cycle==0; frame_done=cycle==799;
                cpu=c>=8?(cycle%5!=0):((c&4)!=0&&cycle%7==3);
                cpu_addr=((256+((cycle*7)&255))<<2)|(cycle&3);
                @(posedge clk); #1;
                $fwrite(trace,"%0d %0d %0d %0d %0d %0d %0d %0d ",c,cycle,cpu,cpu_addr>>2,ack0,ack1,acks,bus0);
                $fwrite(trace,"%0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d ",
                    l0.state_r,l0.bus_addr,l0.bus_strobe_r,l0.htile_cnt_r,l0.word_cnt_r,l0.lb_wridx_r,
                    l1.state_r,l1.bus_addr,l1.bus_strobe_r,l1.htile_cnt_r,l1.word_cnt_r,l1.lb_wridx_r);
                $fwrite(trace,"%0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d ",
                    spr.sf_state_r,spr.sprite_idx_r,spr.state_r,spr.xcnt_r,spr.render_time_r,spr.bus_addr_r,spr.bus_strobe_r,
                    {spr.sprite_x_r,spr.sprite_mode_r,3'b0,spr.sprite_addr_r},
                    {spr.sprite_width_r,spr.sprite_palette_offset_r,spr.sprite_collision_mask_r,spr.sprite_z_r,spr.sprite_hflip_r},
                    attr,spr.render_data_r,spr.linebuf_idx_r,dest,spr.cur_collision_mask_r,spr.frame_collision_mask_r);
                $fwrite(trace,"%0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d\n",
                    l0.render_data_r,l0.render_mapdata_r,l0.xcnt_r,l0.render_busy_r,l0.render_start,l0.linebuf_wridx,l0.linebuf_wrdata,l0.linebuf_wren,
                    l1.render_data_r,l1.render_mapdata_r,l1.xcnt_r,l1.render_busy_r,l1.render_start,l1.linebuf_wridx,l1.linebuf_wrdata,l1.linebuf_wren);
                @(negedge clk);
            end
            for(i=0;i<1024;i=i+1) $fwrite(buffers,"%c",layer0[i]);
            for(i=0;i<1024;i=i+1) $fwrite(buffers,"%c",layer1[i]);
            for(i=0;i<1024;i=i+1) $fwrite(buffers,"%c%c",sprites[i][7:0],sprites[i][15:8]);
        end
        $fclose(trace); $fclose(buffers); $display("PASS: generated 16 shared VRAM/render cases, 12800 clocks"); $finish;
    end
endmodule
