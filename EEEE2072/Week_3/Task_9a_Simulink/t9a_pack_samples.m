function pkt = t9a_pack_samples(samples, seq)
%T9A_PACK_SAMPLES PC to STM32 packet: AA 55 seq len payload(uint16 LE) CRC16(MSB first).
n = numel(samples);
pkt = zeros(2*n + 6, 1, 'uint8');
pkt(1) = uint8(170); pkt(2) = uint8(85);
pkt(3) = uint8(mod(seq, 256)); pkt(4) = uint8(mod(n, 256));
for k = 1:n
    s = uint16(samples(k));
    pkt(3 + 2*k) = uint8(bitand(s, uint16(255)));
    pkt(4 + 2*k) = uint8(bitshift(s, -8));
end
crc = t9a_crc16(pkt(3:2*n + 4));
pkt(2*n + 5) = uint8(bitshift(crc, -8));
pkt(2*n + 6) = uint8(bitand(crc, uint16(255)));
end
