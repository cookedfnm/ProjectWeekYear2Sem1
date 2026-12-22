function [f_hz, v_kmh, status, snr_db, amp_v] = t9a_peak_speed(P, Fs, N, f_min, f_max, snr_min_dB, amp_min_V, use_interp, use_notarget, f0, c0, frame_ok)
%T9A_PEAK_SPEED STM32 firmware model: peak search on the one-sided Hann-windowed
% power spectrum P (N/2+1 bins of |X|^2), then Doppler frequency to speed.
% status: 0 = target, 1 = no target, 2 = frame lost on UART
df = Fs/N;
k1 = max(2, floor(f_min/df) + 1); k2 = min(N/2, ceil(f_max/df) + 1);
[pk, i] = max(P(k1:k2)); k = k1 + i - 1;
band = P(k1:k2);
noise = (sum(band) - pk)/max(1, numel(band) - 1);
snr_db = 10*log10(pk/max(noise, 1e-30));
amp_v = 2*sqrt(pk)/(N*0.5);           % Hann coherent gain 0.5, one-sided
delta = 0;
if use_interp && k > k1 && k < k2
    a = log(max(P(k - 1), 1e-30)); b = log(pk); g = log(max(P(k + 1), 1e-30));
    den = a - 2*b + g;
    if den ~= 0; delta = 0.5*(a - g)/den; end
end
f_hz = (k - 1 + delta)*df;
v_kmh = 3.6*f_hz*c0/(2*f0);
status = 0;
if use_notarget && (snr_db < snr_min_dB || amp_v < amp_min_V); status = 1; end
if ~frame_ok; status = 2; end
if status ~= 0; f_hz = 0; v_kmh = 0; end
end
