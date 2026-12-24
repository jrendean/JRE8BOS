`timescale 1ns/1ps
// Execute upstream R48 address/cache RTL and VRAM write-mask logic. RAM read
// bytes are independent test inputs; this fixture does not model analog RAM.
module main_ram(input clk,input [14:0] bus_addr,input [31:0] bus_wrdata,
    input [7:0] bus_wrnibblesel,output [31:0] bus_rddata,input bus_write);
    assign bus_rddata=0;
endmodule
module test_fx;
    reg clk=0; always #20 clk=~clk;
    reg reset=1,do_read=0,do_write=0,addrsel=0;
    reg [4:0] address=0;
    reg [5:0] dcsel=0;
    reg [7:0] value=0,vram=0;
    wire [16:0] a0,a1,ib_addr;
    wire n0,n1,ni0,ni1,d0,d1;
    wire [3:0] i0,i1;
    wire [7:0] data0,data1,cache8,wrdata,fill_low,fill_high;
    wire [31:0] cache32;
    wire nibble,four,cache_write,transparent,cycle,write,strobe;
    addr_data dut(.clk(clk),.reset(reset),.do_read(do_read),.do_write(do_write),
        .access_addr(address),.write_data(value),.vram_rddata(vram),.vram_addr_select(addrsel),.dc_select(dcsel),
        .vram_addr_0(a0),.vram_addr_1(a1),.vram_addr_nib_0(n0),.vram_addr_nib_1(n1),
        .vram_addr_incr_0(i0),.vram_addr_incr_1(i1),.vram_addr_nib_incr_0(ni0),.vram_addr_nib_incr_1(ni1),
        .vram_addr_decr_0(d0),.vram_addr_decr_1(d1),.vram_data0(data0),.vram_data1(data1),
        .ib_addr(ib_addr),.ib_addr_nibble(nibble),.ib_4bit_mode(four),.ib_cache_write_enabled(cache_write),
        .ib_transparency_enabled(transparent),.ib_one_byte_cache_cycling(cycle),.ib_mult_accum_cache32(cache32),
        .ib_cache8(cache8),.ib_wrdata(wrdata),.ib_write(write),.ib_do_access(strobe),
        .fx_fill_length_low(fill_low),.fx_fill_length_high(fill_high));
    vram_if memory(.clk(clk),.if0_addr(ib_addr),.if0_addr_nibble(nibble),.if0_4bit_mode(four),
        .if0_cache_write_enabled(cache_write),.if0_transparency_enabled(transparent),
        .if0_one_byte_cache_cycling(cycle),.if0_cache8(cache8),.if0_mult_accum_cache32(cache32),
        .if0_wrdata(wrdata),.if0_strobe(strobe),.if0_write(write),
        .if1_addr(15'd0),.if1_strobe(1'b0),.if2_addr(15'd0),.if2_strobe(1'b0),.if3_addr(15'd0),.if3_strobe(1'b0));
    integer fd,rows=0,p,dir,idx,j,k;
    reg recording=0;
    reg [31:0] rng=32'h51a9c37d;
    reg [1023:0] path;
    task put(input [31:0] x);
        if(recording && (^x === 1'bx)) $fatal(1,"unknown value at recorded clock %0d",rows);
        $fwrite(fd,"%c%c%c%c",x[7:0],x[15:8],x[23:16],x[31:24]);
    endtask
    task sample;
        begin
            put(reset);put(do_read);put(do_write);put(address);put(dcsel);put(addrsel);put(value);put(vram);
            put(a0);put(a1);put({i0,d0,ni0,n0,a0[16]});put({i1,d1,ni1,n1,a1[16]});
            put(data0);put(data1);
            put({dut.fx_transparency_enabled_r,dut.fx_cache_write_enabled_r,dut.fx_cache_fill_enabled_r,
                dut.fx_one_byte_cache_cycling_r,dut.fx_16bit_hop_r,dut.fx_4bit_mode_r,dut.fx_addr1_mode_r});
            put({dut.fx_tiledata_base_address_r,dut.fx_apply_clip_r,dut.fx_2bit_polygon_pixels_r});
            put({dut.fx_map_base_address_r,dut.fx_map_size_r});
            put({2'd0,dut.fx_add_or_sub_r,dut.fx_mult_enabled_r,3'd0,dut.fx_cache_increment_mode_r});
            put({dut.fx_cache_byte_index_r,dut.fx_cache_nibble_index_r});put(dut.fx_16bit_hop_start_index_r);
            put(dut.fx_pixel_pos_x_r);put(dut.fx_pixel_pos_y_r);put(dut.fx_pixel_incr_x_r);put(dut.fx_pixel_incr_y_r);
            put(dut.fx_pixel_incr_x_times_32_r);put(dut.fx_pixel_incr_y_times_32_r);
            put(dut.ib_cache32_r);put({dut.mult_accum.i_mult16x16.rQ,dut.mult_accum.i_mult16x16.rS});
            put(dut.fx_reset_accum_r);put(dut.fx_accumulate_r);put(dut.fx_2bit_poke_mode_r);
            put(dut.fx_use_result_as_tileindex_r);put(dut.fx_calculate_addr1_based_on_position_r);
            put(dut.fx_calculate_addr1_based_on_tileindex_r);put(dut.fx_increment_on_overflow_r);
            put(dut.fetch_ahead_r);put(dut.fetch_ahead_port_r);put(dut.save_result_r);put(dut.save_result_port_r);
            put(ib_addr);put({cycle,transparent,cache_write,four,nibble});put(wrdata);put(write);put(strobe);
            put(cache32);put(cache8);put(fill_low);put(fill_high);
            put(memory.ram_wrdata);put(memory.ram_wrnibblesel);put(memory.ram_addr);put(memory.ram_write);put(memory.if0_ack_next);
            rows=rows+1;
        end
    endtask
    task tick(input rst,input rd,input wr,input [4:0] regaddr,input [5:0] dc,input sel,input [7:0] data);
        begin
            @(negedge clk);
            rng=rng^(rng<<13);rng=rng^(rng>>17);rng=rng^(rng<<5);
            reset=rst;do_read=rd;do_write=wr;address=regaddr;dcsel=dc;addrsel=sel;value=data;vram=rng[23:16];
            @(posedge clk);#1;if(recording) sample;
        end
    endtask
    task idle(input integer count);
        integer q;begin for(q=0;q<count;q=q+1) tick(0,0,0,0,0,0,0);end
    endtask
    task wr(input [5:0] dc,input [4:0] regaddr,input [7:0] data,input sel);
        begin tick(0,0,1,regaddr,dc,sel,data);idle(2);end
    endtask
    task rd(input [5:0] dc,input [4:0] regaddr);
        begin tick(0,1,0,regaddr,dc,0,0);idle(5);end
    endtask
    task addr(input sel,input [7:0] low,input [7:0] high,input [7:0] flags);
        begin wr(0,0,low,sel);wr(0,1,high,sel);wr(0,2,flags,sel);end
    endtask
    initial begin
        if(!$value$plusargs("trace=%s",path)) $fatal(1,"missing trace path");
        fd=$fopen(path,"wb");if(!fd) $fatal(1,"cannot create trace");
        put(32'h5846384a);put(1);
        tick(1,0,0,0,0,0,0);tick(0,0,1,12,2,0,128);idle(4);recording=1;
        idle(2);
        // Every byte-step, sign and port, including the 17-bit wrap.
        for(p=0;p<2;p=p+1) for(dir=0;dir<2;dir=dir+1) for(idx=0;idx<16;idx=idx+1) begin
            addr(p,dir?8'h10:8'hf0,dir?0:255,(idx<<4)|(dir?8:1));rd(0,3+p);
        end
        // Nibble half-steps and 16-bit hops, including negative nibble steps.
        wr(2,9,4,0);
        for(p=0;p<2;p=p+1) for(dir=0;dir<2;dir=dir+1) begin
            addr(p,255,255,5|(dir?8:0));for(j=0;j<8;j=j+1) rd(0,3+p);
        end
        wr(2,9,8,0);addr(1,1,0,48);for(j=0;j<6;j=j+1) rd(0,4);
        addr(1,3,0,224);for(j=0;j<6;j=j+1) rd(0,4);
        // Cache byte/nibble filling and each increment/index mode.
        for(k=0;k<4;k=k+1) begin
            wr(2,9,32|((k&1)?4:0),0);wr(2,12,(k&2)?1:0,0);
            for(j=0;j<12;j=j+1) rd(0,3+(j&1));
        end
        // All nibble masks, transparency and cache cycling on main/reserved RAM.
        wr(6,9,8'h10,0);wr(6,10,8'h02,0);wr(6,11,8'h30,0);wr(6,12,8'h04,0);
        for(k=0;k<16;k=k+1) begin
            wr(2,9,((k&1)?64:0)|((k&2)?128:0)|((k&4)?4:0)|((k&8)?16:0),0);
            addr(0,k&3,0,16);wr(0,3,k*17,0);wr(0,3,0,0);
        end
        addr(0,192,249,1);wr(2,9,255,0);wr(0,3,90,0); // audio
        addr(0,1,250,1);wr(0,3,255,0); // palette
        addr(0,0,252,1);wr(0,3,255,0); // attributes
        // Signed multiplication, accumulated carry/overflow and subtraction.
        wr(2,9,0,0);wr(6,9,0,0);wr(6,10,128,0);wr(6,11,255,0);wr(6,12,127,0);
        wr(2,12,144,0);for(j=0;j<8;j=j+1) rd(6,10);
        wr(2,12,48,0);for(j=0;j<5;j=j+1) rd(6,10);rd(6,9);
        // Line slopes, signed overflow and both address increments.
        wr(2,9,1,0);addr(0,0,0,176);addr(1,240,255,17);
        wr(3,9,0,0);wr(3,10,1,0);wr(3,11,128,0);wr(3,12,127,0);
        for(j=0;j<10;j=j+1) begin wr(0,4,j,0);rd(0,4);end
        wr(3,10,127,0);for(j=0;j<10;j=j+1) rd(0,4);
        // Polygon fill lengths, negative starts and 2-bit poke positions.
        wr(2,9,2,0);wr(4,9,240,0);wr(4,10,7,0);wr(4,11,10,0);wr(4,12,0,0);
        for(j=0;j<5;j=j+1) begin rd(0,3);rd(0,4);wr(0,4,0,0);end
        wr(2,9,22,0);wr(2,10,1,0);
        for(j=0;j<4;j=j+1) begin wr(0,0,j,1);wr(0,4,j<<6,0);end
        // Affine map sizes, clipping, 4/8-bit tiles and subpixel/x32 slopes.
        for(k=0;k<4;k=k+1) begin
            wr(2,9,3|((k&1)?4:0),0);wr(2,10,130,0);wr(2,11,64|k,0);
            wr(3,9,129,0);wr(3,10,128,0);wr(3,11,255,0);wr(3,12,127,0);
            wr(4,9,7,0);wr(4,10,0,0);wr(4,11,255,0);wr(4,12,7,0);
            wr(5,9,85,0);wr(5,10,170,0);
            for(j=0;j<5;j=j+1) rd(0,4);
        end
        // Dense consecutive accesses exercise priorities and in-flight state.
        for(k=0;k<1000;k=k+1) begin
            case(rng[2:0])
                0: tick(0,0,1,0,0,rng[6],rng[15:8]);
                1: tick(0,0,1,2,0,rng[6],rng[15:8]);
                2: tick(0,1,0,3+rng[6],0,0,0);
                3: tick(0,0,1,3+rng[6],0,0,rng[15:8]);
                4: tick(0,0,1,9+rng[4:3],2+(rng[9:7]%5),0,rng[23:16]);
                5: tick(0,1,0,9+rng[3],6,0,0);
                6: tick(0,0,1,1,0,rng[6],rng[15:8]);
                7: idle(1);
            endcase
        end
        idle(20);tick(1,0,0,0,0,0,0);idle(8);
        $fclose(fd);$display("PASS: generated %0d independent R48 FX clocks",rows);$finish;
    end
endmodule
