module debounce
(
    input clk,
    input bin,        // Active low button input (pressed = 0)
    output reg bout   // Clean button output (pressed = 0)
);
    reg [14:0] counter = 0;
    reg btn_prev = 1;
    reg btn_clean = 1;
    
    always @(posedge clk) begin
        // If button state changed, start debouncing
        if (bin != btn_clean) begin
            if (counter == 0) begin
                // Max count reached, update clean state
                btn_clean <= bin;
            end else begin
                // Keep counting down
                counter <= counter - 1;
            end
        end else if (bin != btn_prev) begin
            // Button state changed, start counter
            counter <= 15'b111111111111111;
        end
        
        // Remember previous raw state
        btn_prev <= bin;
    end
    
    // Output the clean button state
    assign bout = btn_clean;
endmodule
