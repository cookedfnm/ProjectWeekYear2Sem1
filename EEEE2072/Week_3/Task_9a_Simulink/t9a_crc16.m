function crc = t9a_crc16(bytes)
%T9A_CRC16 CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF) over a uint8 vector.
crc = uint16(65535);
for k = 1:numel(bytes)
    crc = bitxor(crc, bitshift(uint16(bytes(k)), 8));
    for b = 1:8
        if bitand(crc, uint16(32768))
            crc = bitxor(bitshift(crc, 1), uint16(4129));
        else
            crc = bitshift(crc, 1);
        end
    end
end
end
