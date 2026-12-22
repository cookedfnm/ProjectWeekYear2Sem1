function [rx, nerr] = t9a_uart_channel(tx, u, ber)
%T9A_UART_CHANNEL 8N1 serial line with random bit errors.
% u is a uniform random vector (10 per byte, from a seeded Random Number block).
% A flipped data bit corrupts that bit; a flipped start or stop bit is a
% framing error, modelled as the byte arriving as 0x00.
rx = tx; nerr = 0;
for k = 1:numel(tx)
    flips = u(10*(k - 1) + 1 : 10*k) < ber;
    if any(flips)
        nerr = nerr + 1;
        if flips(1) || flips(10)
            rx(k) = uint8(0);
        else
            m = uint8(0);
            for b = 1:8
                if flips(b + 1); m = bitor(m, bitshift(uint8(1), b - 1)); end
            end
            rx(k) = bitxor(tx(k), m);
        end
    end
end
end
