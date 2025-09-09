module debouncer (
    input clk,
    input btn_in,
    output reg btn_out
);
    // Reduce debounce time and use shorter counter
    parameter DEBOUNCE_TIME = 50000;  // ~0.5ms at 100MHz
    
    reg [15:0] counter;
    reg sync_1, sync_2;
    
    // Initialize all registers
    initial begin
        counter = 0;
        sync_1 = 0;
        sync_2 = 0;
        btn_out = 0;
    end

    // Double synchronizer with edge detection
    always @(posedge clk) begin
        sync_1 <= btn_in;
        sync_2 <= sync_1;
    end
    
    always @(posedge clk) begin
        if (sync_2 != btn_out) begin
            if (counter == DEBOUNCE_TIME-1) begin
                btn_out <= sync_2;
                counter <= 0;
            end else begin
                counter <= counter + 1;
            end
        end else begin
            counter <= 0;
        end
    end

endmodule