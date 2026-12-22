% task9a_params.m  EEEE2072 Group 19, Task 9a (optional)
% Parameters for the Simulink Doppler radar system with a UART link to a
% simulated STM32. Run before building or simulating the model.
% Values marked [report] come from the Technical Report; [fw] from the
% group firmware (week_2_3); [model] are modelling choices explained in the report.

%% Radar (HB100, continuous wave)
f0      = 10.525e9;          % HB100 transmit frequency (Hz) [report]
c0      = 299792458;         % speed of light (m/s)
lambda  = c0/f0;             % wavelength (m)
Fs_rf   = 20e3;              % complex-baseband simulation rate (Hz) [model]
N_rf    = 512;               % samples per radar frame [model]
T_frame = N_rf/Fs_rf;        % 25.6 ms per frame
Pt      = 0.01;              % transmit power (W) [model, cancels in calibration]
rcs_car = 10;                % car radar cross-section (m^2) [model]
R_ref   = 10;                % calibration range (m) [model]
A_ref   = 0.200;             % IF amplitude at R_ref (V peak) = 400 mV p-p, Week 1 test level [report]
Pr_ref  = Pt*rcs_car*lambda^2/((4*pi)^3*R_ref^4);  % radar equation, received power at R_ref
K_cal   = A_ref/sqrt(Pr_ref);                        % volts per sqrt(W) at the mixer output
noise_mV = 5;                % IF noise (mV rms) [model, same level as report Table 16]
noise_seed = 2072;

%% Analogue front end, ADC channel (PCB) [report 3.1]
R1 = 10e3; C1 = 82e-9; R2 = 10e3; C2 = 27e-9;  % band-pass stage
Rin = 1e3; Rf = 5.6e3;                          % second inverting stage, gain 5.6
Vbias = 1.65; Vout_min = 0.10; Vout_max = 3.20; % single 3.3 V supply, output swing
b_s = [-R2*C1 0];                               % H1(s) numerator
a_s = conv([R1*C1 1],[R2*C2 1]);                % H1(s) denominator
[b_fe, a_fe] = bilinear(b_s*(-Rf/Rin), a_s, Fs_rf, 338);  % prewarped at the 338 Hz peak

%% ADC [fw]
Fs_adc  = 5000;              % TIM6 trigger rate (Hz)
D_adc   = Fs_rf/Fs_adc;      % 4, no anti-alias filter: aliasing is modelled
adc_bits = 12; Vref = 3.3;
N_fft   = 1024;              % samples per FFT frame
df      = Fs_adc/N_fft;      % 4.88 Hz bin width
hann_win = 0.5 - 0.5*cos(2*pi*(0:N_fft-1)'/(N_fft-1));  % same formula as processing.c

%% UART link, 115200 baud, 8N1 [fw]
baud      = 115200;
N_pkt     = 128;                         % ADC samples per packet (one radar frame)
pkt_bytes = 2 + 1 + 1 + 2*N_pkt + 2;     % sync(2) seq len payload CRC16 = 262
res_bytes = 2 + 1 + 1 + 2 + 2 + 2;       % sync(2) seq status f*10 v*100 CRC16 = 10
link_util = (pkt_bytes*10/baud)/T_frame; % fraction of the link used, PC to STM32
ber       = 0;                           % bit error rate on each UART direction
crc_check = 1;                           % 0 none, 1 drop the FFT frame, 2 conceal bad packets
max_bad   = 0;                           % bad packets allowed per FFT frame (used with crc_check = 2)
uart_seed = 19;

%% Firmware processing
% fw_mode 0 = final demo firmware, week_2_3 processing.c (Drive, 24 Nov 2026):
%   mean removal, Hann 0.5-0.5cos(2*pi*i/(N-1)), arm_rfft_fast_f32, largest bin
%   k = 1..N/2-1, no "No target" test.
% fw_mode 1 = improved processing from report section 6.3: Gaussian peak
%   interpolation, search band 40 to 2400 Hz, no-target test (12 dB, 10 mV).
fw_mode = 0;
[f_min, f_max, use_interp, use_notarget] = t9a_fw_settings(fw_mode, Fs_adc/N_fft, N_fft);
snr_min_dB = 12;                          % improved mode only
amp_min_V  = 0.010;                       % improved mode only
v_limit_kmh = 25;                         % speed limit for the over-speed flag [report]

%% Default scenario: single car, constant speed (overwritten by run_task9a)
T_stop  = 1.0;
tgt_pos0 = [20; 0.5; 0];
tgt_vel  = struct('time', [0; 100], 'signals', struct('values', [-6.836 0 0; -6.836 0 0], 'dimensions', 3));
