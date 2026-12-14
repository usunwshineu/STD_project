// acia.v - strippped-down version of MC6850 ACIA with home-made TX/RX
// 03-02-19 E. Brombaugh

module acia(
	input clk,				// system clock
	input rst,				// system reset
	input cs,				// chip select
	input we,				// write enable
	input rs,				// register select
	input rx,				// serial receive
	input [7:0] din,		// data bus input
	output reg [7:0] dout,	// data bus output
	output tx,				// serial tx_start
	output irq				// high-true interrupt request
);
	// hard-coded bit-rate
	// 256000 = the LD2450 radar's default rate. RX listens to the radar,
	// TX still goes to the USB-UART converter (set the PC terminal to 256000).
	localparam sym_rate = 256000;
    localparam clk_freq = 12000000;	// clk_12, no PLL (was 24 MHz in emeb design)
    localparam sym_cnt = (clk_freq + sym_rate/2) / sym_rate;	// rounded: 47 -> 0.3% error
	localparam SCW = $clog2(sym_cnt);
	
	wire [SCW-1:0] sym_cntr = sym_cnt;
	reg [7:0] fifo_head;	// oldest byte in the RX FIFO (see below)
	
	// generate tx_start signal on write to register 1
	wire tx_start = cs & rs & we;
	
	// load control register
	reg [1:0] counter_divide_select, tx_start_control;
	reg [2:0] word_select; // dummy
	reg receive_interrupt_enable;
	always @(posedge clk)
	begin
		if(rst)
		begin
			counter_divide_select <= 2'b00;
			word_select <= 3'b000;
			tx_start_control <= 2'b00;
			receive_interrupt_enable <= 1'b0;
		end
		else if(cs & ~rs & we)
			{
				receive_interrupt_enable,
				tx_start_control,
				word_select,
				counter_divide_select
			} <= din;
	end
	
	// acia reset generation
	wire acia_rst = rst | (counter_divide_select == 2'b11);
	
	// load dout with either status or rx data
	wire [7:0] rx_dat, status;
	always @(posedge clk)
	begin
		if(rst)
		begin
			dout <= 8'h00;
		end
		else
		begin
			if(cs & ~we)
			begin
				if(rs)
					dout <= fifo_head;		// oldest received byte
				else
					dout <= status;
			end
		end
	end
	
	// tx empty is cleared when tx_start starts, cleared when tx_busy deasserts
	reg txe;
	wire tx_busy;
	reg prev_tx_busy;
	always @(posedge clk)
	begin
		if(rst)
		begin
			txe <= 1'b1;
			prev_tx_busy <= 1'b0;
		end
		else
		begin
			prev_tx_busy <= tx_busy;
			
			if(tx_start)
				txe <= 1'b0;
			else if(prev_tx_busy & ~tx_busy)
				txe <= 1'b1;
		end
	end
	
	// Receive FIFO, 256 bytes.
	// The radar sends 30-byte frames in bursts. The old 1-byte buffer lost
	// bytes unless the CPU read each one within 39 us. The FIFO keeps them
	// until a task gets round to reading them.
	//   push: a byte arrives (rx_stb)
	//   pop:  the CPU reads the data register
	// cs must be high for only ONE clock per bus access (see system.v),
	// otherwise one read would pop two bytes.
	// "rxf" (status bit 0) now means "FIFO not empty".
	wire rx_stb;
	reg [7:0] fifo_mem [0:255];
	reg [7:0] fifo_wr, fifo_rd;		// 8-bit pointers wrap round by themselves
	reg [8:0] fifo_count;			// 0..256
	wire fifo_push = rx_stb & (fifo_count != 9'd256);	// full: byte is dropped
	wire fifo_pop  = cs & rs & ~we & (fifo_count != 9'd0);
	wire rxf = (fifo_count != 9'd0);

	always @(posedge clk)
	begin
		if(fifo_push)
			fifo_mem[fifo_wr] <= rx_dat;
		fifo_head <= fifo_mem[fifo_rd];
	end

	always @(posedge clk)
	begin
		if(rst)
		begin
			fifo_wr <= 8'd0;
			fifo_rd <= 8'd0;
			fifo_count <= 9'd0;
		end
		else
		begin
			if(fifo_push)
				fifo_wr <= fifo_wr + 8'd1;
			if(fifo_pop)
				fifo_rd <= fifo_rd + 8'd1;
			if(fifo_push & ~fifo_pop)
				fifo_count <= fifo_count + 9'd1;
			else if(fifo_pop & ~fifo_push)
				fifo_count <= fifo_count - 9'd1;
		end
	end
	
	// assemble status byte
	wire rx_err;
	assign status = 
	{
		irq,				// bit 7 = irq - forced inactive
		1'b0,				// bit 6 = parity error - unused
		rx_err,			    // bit 5 = overrun error - same as all errors
		rx_err,			    // bit 4 = framing error - same as all errors
		1'b0,				// bit 3 = /CTS - forced active
		1'b0,				// bit 2 = /DCD - forced active
		txe,				// bit 1 = tx_start empty
		rxf					// bit 0 = receive full
	};
	
	// Async Receiver
	acia_rx #(
		.SCW(SCW),				// rate counter width
		.sym_cnt(sym_cnt)		// rate count value
	)
	my_rx(
		.clk(clk),				// system clock
		.rst(acia_rst),			// system reset
		.rx_serial(rx),		    // raw serial input
		.rx_dat(rx_dat),        // received byte
		.rx_stb(rx_stb),        // received data available
		.rx_err(rx_err)         // received data error
	);
	
	// Transmitter
	acia_tx #(
		.SCW(SCW),              // rate counter width
		.sym_cnt(sym_cnt)       // rate count value
	)
	my_tx(
		.clk(clk),				// system clock
		.rst(acia_rst),			// system reset
		.tx_dat(din),           // transmit data byte
		.tx_start(tx_start),    // trigger transmission
		.tx_serial(tx),         // tx serial output
		.tx_busy(tx_busy)       // tx is active (not ready)
	);

	// generate IRQ
	assign irq = (rxf & receive_interrupt_enable) | ((tx_start_control==2'b01) & txe);

endmodule
