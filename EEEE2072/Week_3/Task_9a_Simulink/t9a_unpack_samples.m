function [samples, ok, seq] = t9a_unpack_samples(pkt, n, crc_check)
%T9A_UNPACK_SAMPLES STM32 side: check sync, length and CRC, then decode samples.
% crc_check: 0 = no check, 1 = drop frame on a bad packet, 2 = conceal bad packets
samples = zeros(n, 1, 'uint16');
seq = double(pkt(3));
ok = pkt(1) == uint8(170) && pkt(2) == uint8(85) && double(pkt(4)) == mod(n, 256);
crc = t9a_crc16(pkt(3:2*n + 4));
crc_rx = bitor(bitshift(uint16(pkt(2*n + 5)), 8), uint16(pkt(2*n + 6)));
if crc_check
    ok = ok && (crc == crc_rx);
end
for k = 1:n
    samples(k) = bitor(uint16(pkt(3 + 2*k)), bitshift(uint16(pkt(4 + 2*k)), 8));
    if samples(k) > 4095; samples(k) = uint16(4095); end   % 12-bit ADC range
end
if ~ok && crc_check == 2
    samples(:) = uint16(2048);   % concealment: replace a bad packet with mid-scale (zero after mean removal)
end
end
