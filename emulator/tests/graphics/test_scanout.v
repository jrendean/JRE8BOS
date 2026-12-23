`timescale 1ns/1ps
module test_scanout;
    reg clk=0,rst=1,bank=0;
    reg [7:0] scale=128,vscale=128;
    reg [9:0] left=0,right=640;
    reg [8:0] top=0,bottom=480;
    reg [9:0] write_index=0;
    reg [7:0] write0=0,write1=0;
    wire [8:0] line,scanline;
    wire start,erase,next_frame,next_line,next_pixel;
    wire [9:0] read_index;
    wire [7:0] read0,read1,color;
    wire [15:0] sprite;
    wire [3:0] red,green,blue;
    reg [11:0] palette=0;
    integer c,k,i,trace;
    reg [2047:0] path;
    always #20 clk=~clk;
    always @(posedge clk) if(rst) bank<=0; else if(next_line) bank<=!bank;
    always @(posedge clk) palette <= {color[3:0],color[7:4],color[3:0]^color[7:4]};
    composer comp(.rst(rst),.clk(clk),.interlaced(1'b0),.frac_x_incr(scale),.frac_y_incr(vscale),
        .border_color(8'h3c),.active_hstart(left),.active_hstop(right),.active_vstart(top),.active_vstop(bottom),
        .irqline(9'd1),.layer0_enabled(1'b1),.layer1_enabled(1'b1),.sprites_enabled(1'b1),
        .current_field(),.line_irq(),.scanline(scanline),.line_idx(line),.line_render_start(start),
        .lb_rdidx(read_index),.layer0_lb_rddata(read0),.layer1_lb_rddata(read1),.sprite_lb_rddata(sprite),
        .sprite_lb_erase_start(erase),.display_next_frame(next_frame),.display_next_line(next_line),
        .display_next_pixel(next_pixel),.display_current_field(1'b0),.display_data(color));
    layer_line_buffer lb0(.rst(rst),.clk(clk),.active_render_buffer(bank),.renderer_wr_idx(write_index),
        .renderer_wr_data(write0),.renderer_wr_en(!rst),.composer_rd_idx(read_index),.composer_rd_data(read0));
    layer_line_buffer lb1(.rst(rst),.clk(clk),.active_render_buffer(bank),.renderer_wr_idx(write_index),
        .renderer_wr_data(write1),.renderer_wr_en(!rst),.composer_rd_idx(read_index),.composer_rd_data(read1));
    sprite_line_buffer sb(.rst(rst),.clk(clk),.active_render_buffer(bank),.renderer_rd_idx(10'd0),.renderer_rd_data(),
        .renderer_wr_idx(10'd0),.renderer_wr_data(16'd0),.renderer_wr_en(1'b0),.composer_rd_idx(read_index),
        .composer_rd_data(sprite),.composer_erase_start(erase));
    video_vga vga(.rst(rst),.clk(clk),.palette_rgb_data(palette),.next_frame(next_frame),.next_line(next_line),
        .next_pixel(next_pixel),.vblank_pulse(),.vga_r(red),.vga_g(green),.vga_b(blue),.vga_hsync(),.vga_vsync());
    initial begin
        if(!$value$plusargs("trace=%s",path)) path="scanout.csv";
        trace=$fopen(path,"w"); if(!trace) $fatal(1);
        for(c=0;c<4;c=c+1) begin
            @(negedge clk); rst=1;
            repeat(3) begin @(posedge clk); #1; end
            @(negedge clk); rst=0;
            vga.x_counter=0; vga.y_counter=c==3?523:0;
            vga.active_r=0; palette=0;
            comp.display_active=0;
            if(c==3) begin comp.y_counter_r=523; comp.y_counter_rr=522; end
            scale=c==0?128:c==1?64:c==2?255:129;
            vscale=c==2?255:128; left=c==1?12:0; right=c==2?600:640;
            top=c==1?2:0; bottom=480;
            for(i=0;i<512;i=i+1) begin
                lb0.linebuf_a.mem[i]=i; lb0.linebuf_b.mem[i]=i+1; lb0.linebuf_c.mem[i]=i+2;
                lb1.linebuf_a.mem[i]=i%3==0?i+7:0; lb1.linebuf_b.mem[i]=i%3==0?i+8:0; lb1.linebuf_c.mem[i]=i%3==0?i+9:0;
            end
            for(i=0;i<256;i=i+1) begin
                sb.linebuf_1a.mem[i]=16'h3101; sb.linebuf_1b.mem[i]=16'h3202; sb.linebuf_1c.mem[i]=16'h3303; sb.linebuf_1d.mem[i]=0;
                sb.linebuf_2a.mem[i]=16'h3404; sb.linebuf_2b.mem[i]=16'h3505; sb.linebuf_2c.mem[i]=16'h3606; sb.linebuf_2d.mem[i]=0;
            end
            for(k=0;k<2400;k=k+1) begin
                write_index=(k*3)%1024; write0=k*7; write1=k%5==0?k*11:0;
                @(posedge clk); #1;
                $fwrite(trace,"%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d\n",
                    c,k,vga.x_counter,vga.y_counter,comp.scaled_x_counter_r,comp.scaled_y_counter_r,start,
                    comp.vactive_started_r,comp.display_active,bank,read0,read1,sprite,palette,{red,green,blue},
                    sb.composer_wr_idx,sb.composer_wr_en,comp.y_counter_r,comp.y_counter_rr);
                @(negedge clk);
            end
        end
        $fclose(trace); $finish;
    end
endmodule
