% build_task9a_model.m  EEEE2072 Group 19, Task 9a
% Builds Task9a_DopplerRadar_UART.slx from scratch:
%   Car target + HB100 CW radar (Phased Array System Toolbox)
%   -> analogue front end and 12-bit ADC (PCB values from the report)
%   -> UART PC to STM32 (framed packets, CRC-16, bit errors)
%   -> STM32 firmware model (DSP System Toolbox: Buffer, Hann window, FFT)
%   -> UART STM32 to PC (result packets) -> PC decode, displays and logging
here = fileparts(mfilename('fullpath')); cd(here);
clear L S1 S2 S3 S4 S5 logs;
task9a_params;
mdl = 'Task9a_DopplerRadar_UART';
if bdIsLoaded(mdl); close_system(mdl, 0); end
if isfile([mdl '.slx']); delete([mdl '.slx']); end
new_system(mdl); open_system(mdl);
set_param(mdl, 'SolverType', 'Fixed-step', 'Solver', 'FixedStepDiscrete', ...
    'StopTime', 'T_stop', 'EnableMultiTasking', 'off', 'ReturnWorkspaceOutputs', 'on', ...
    'SaveFormat', 'Dataset');
load_system('phasedenvlib'); load_system('phasedtxrxlib'); load_system('dspbuff3'); load_system('dspxfrm3');
L.const = 'simulink/Sources/Constant';
L.fromws = 'simulink/Sources/From Workspace';
L.reshape = 'simulink/Math Operations/Reshape';
L.prod = 'simulink/Math Operations/Product';
L.mathf = 'simulink/Math Operations/Math Function';
L.c2ri = 'simulink/Math Operations/Complex to Real-Imag';
L.gain = 'simulink/Math Operations/Gain';
L.add = 'simulink/Math Operations/Add';
L.rand = 'simulink/Sources/Random Number';
L.urand = 'simulink/Sources/Uniform Random Number';
L.mfun = 'simulink/User-Defined Functions/MATLAB Function';
L.tows = 'simulink/Sinks/To Workspace';
L.disp = 'simulink/Sinks/Display';
L.sub = 'simulink/Ports & Subsystems/Subsystem';
L.in = 'simulink/Sources/In1';
L.out = 'simulink/Sinks/Out1';
L.dtc = 'simulink/Signal Attributes/Data Type Conversion';
L.term = 'simulink/Sinks/Terminator';
L.freesp = 'phasedenvlib/Free Space';
L.target = 'phasedenvlib/Radar Target';
L.platform = 'phasedenvlib/Motion Platform';
L.tx = 'phasedtxrxlib/Transmitter';
L.buffer = 'dspbuff3/Buffer';
L.fft = 'dspxfrm3/FFT';
L.scope = 'simulink/Sinks/Scope';

%% Subsystem 1: car target and HB100 radar
S1 = t9a_sub(mdl, 'Car target and HB100 radar', L, {}, {'IF','vrad_kmh','range_m','f_true'});
add_block(L.const, [S1 '/CW carrier'], 'Value', 'complex(ones(N_rf,1),0)', 'SampleTime', 'T_frame');
add_block(L.tx, [S1 '/HB100 transmitter']);
t9a_set([S1 '/HB100 transmitter'], 'PeakPower', 'Pt', 'GainMethod', 'Linear', 'Gain', '0', 'InUseOutputPort', 'off', 'SampleRateFromInputCheckbox', 'off', 'SampleRate', 'Fs_rf');
add_block(L.freesp, [S1 '/Two-way free space']);
t9a_set([S1 '/Two-way free space'], 'PropagationSpeed', 'c0', 'OperatingFrequency', 'f0', ...
    'TwoWayPropagation', 'on', 'SampleRateFromInputCheckbox', 'off', 'SampleRate', 'Fs_rf', 'MaximumDistance', '1000');
add_block(L.target, [S1 '/Car RCS']);
t9a_set([S1 '/Car RCS'], 'MeanRCS', 'rcs_car', 'OperatingFrequency', 'f0', 'PropagationSpeed', 'c0');
add_block(L.platform, [S1 '/Car motion']);
t9a_set([S1 '/Car motion'], 'MotionModel', 'Velocity', 'InitialPosition', 'tgt_pos0', 'VelocitySource', 'Input port', 'SampleRateFromInputCheckbox', 'off', 'SampleRate', '1/T_frame');
add_block(L.fromws, [S1 '/Car velocity profile'], 'VariableName', 'tgt_vel', 'SampleTime', 'T_frame', 'OutputAfterFinalValue', 'Holding final value');
add_block(L.reshape, [S1 '/to 3x1'], 'OutputDimensionality', 'Customize', 'OutputDimensions', '[3 1]');
add_block(L.const, [S1 '/Radar position'], 'Value', '[0;0;0]', 'SampleTime', 'T_frame');
add_block(L.const, [S1 '/Radar velocity'], 'Value', '[0;0;0]', 'SampleTime', 'T_frame');
add_block(L.mathf, [S1 '/conj (LO)'], 'Operator', 'conj');
add_block(L.prod, [S1 '/HB100 mixer']);
add_block(L.c2ri, [S1 '/IF = Re'], 'Output', 'Real');
add_block(L.gain, [S1 '/IF calibration'], 'Gain', 'K_cal');
add_block(L.mfun, [S1 '/IF + receiver noise']);
t9a_code([S1 '/IF + receiver noise'], {
 'function y = fcn(x, noise_mV)'
 '% white Gaussian noise at the HB100 IF output, independent for every sample'
 'y = x + (noise_mV/1000)*randn(size(x));'}, {'noise_mV'});
add_block(L.mfun, [S1 '/Ground truth']);
t9a_code([S1 '/Ground truth'], {
 'function [vrad_kmh, range_m, f_true] = fcn(pos, vel, f0, c0)'
 '% radial speed seen by the radar at the origin (positive = approaching)'
 'range_m = norm(pos);'
 'vr = -dot(vel, pos)/max(range_m, 1e-6);'
 'vrad_kmh = 3.6*vr;'
 'f_true = 2*vr*f0/c0;'}, {'f0','c0'});
t9a_wire(S1, {
 'CW carrier/1','HB100 transmitter/1'; 'HB100 transmitter/1','Two-way free space/1';
 'Radar position/1','Two-way free space/2'; 'Car motion/1','Two-way free space/3';
 'Radar velocity/1','Two-way free space/4'; 'Car motion/2','Two-way free space/5';
 'Two-way free space/1','Car RCS/1';
 'Car velocity profile/1','to 3x1/1'; 'to 3x1/1','Car motion/1';
 'Car RCS/1','HB100 mixer/1'; 'CW carrier/1','conj (LO)/1'; 'conj (LO)/1','HB100 mixer/2';
 'HB100 mixer/1','IF = Re/1'; 'IF = Re/1','IF calibration/1'; 'IF calibration/1','IF + receiver noise/1';
 'IF + receiver noise/1','IF/1';
 'Car motion/1','Ground truth/1'; 'Car motion/2','Ground truth/2';
 'Ground truth/1','vrad_kmh/1'; 'Ground truth/2','range_m/1'; 'Ground truth/3','f_true/1'});

%% Subsystem 2: analogue front end (PCB) and ADC
S2 = t9a_sub(mdl, 'Analogue front end and ADC', L, {'IF'}, {'adc_code'});
add_block(L.mfun, [S2 '/Band-pass x5.6, bias, ADC']);
t9a_code([S2 '/Band-pass x5.6, bias, ADC'], {
 'function code = fcn(x, b_fe, a_fe, Vbias, Vout_min, Vout_max, D_adc, Vref)'
 '% Week 1 ADC channel: band-pass stage (R1 C1 R2 C2) and x5.6 stage, discretised'
 '% at Fs_rf by the bilinear transform; 1.65 V bias; output limited by the 3.3 V rail.'
 '% STM32 ADC: every D_adc-th sample (5 kHz, no anti-alias filter) quantised to 12 bits.'
 'persistent z'
 'if isempty(z); z = zeros(max(numel(a_fe), numel(b_fe)) - 1, 1); end'
 '[y, z] = filter(b_fe, a_fe, x, z);'
 'v = min(max(y + Vbias, Vout_min), Vout_max);'
 'vs = v(1:D_adc:end);'
 'code = uint16(min(max(round(vs/Vref*4095), 0), 4095));'}, ...
 {'b_fe','a_fe','Vbias','Vout_min','Vout_max','D_adc','Vref'});
t9a_wire(S2, {'IF/1','Band-pass x5.6, bias, ADC/1'; 'Band-pass x5.6, bias, ADC/1','adc_code/1'});

%% Subsystem 3: UART PC to STM32
S3 = t9a_sub(mdl, 'UART PC to STM32', L, {'adc_code'}, {'rx_bytes','byte_errors'});
add_block(L.mfun, [S3 '/Pack frame + CRC16']);
t9a_code([S3 '/Pack frame + CRC16'], {
 'function pkt = fcn(samples)'
 'persistent seq'
 'if isempty(seq); seq = 0; end'
 'pkt = t9a_pack_samples(samples, seq);'
 'seq = mod(seq + 1, 256);'}, {});
add_block(L.mfun, [S3 '/115200 baud 8N1 line']);
t9a_code([S3 '/115200 baud 8N1 line'], {
 'function [rx, nerr] = fcn(tx, ber)'
 'u = rand(10*numel(tx), 1);   % one draw per bit: start, 8 data, stop'
 '[rx, nerr] = t9a_uart_channel(tx, u, ber);'}, {'ber'});
t9a_wire(S3, {'adc_code/1','Pack frame + CRC16/1'; 'Pack frame + CRC16/1','115200 baud 8N1 line/1';
 '115200 baud 8N1 line/1','rx_bytes/1'; '115200 baud 8N1 line/2','byte_errors/1'});

%% Subsystem 4: STM32 firmware model
S4 = t9a_sub(mdl, 'STM32 firmware model', L, {'rx_bytes'}, {'result_pkt','P','pkt_err','adc_V'});
add_block(L.mfun, [S4 '/USART2 RX: check + unpack']);
t9a_code([S4 '/USART2 RX: check + unpack'], {
 'function [v, ok, nbad] = fcn(pkt, N_pkt, crc_check, Vref)'
 'persistent bad'
 'if isempty(bad); bad = 0; end'
 '[s, ok, ~] = t9a_unpack_samples(pkt, N_pkt, crc_check);'
 'if ~ok; bad = bad + 1; end'
 'nbad = bad;'
 'v = double(s)*Vref/4095;'}, {'N_pkt','crc_check','Vref'});
add_block(L.buffer, [S4 '/ADC frame 1024']);
t9a_set([S4 '/ADC frame 1024'], 'N', 'N_fft', 'V', '0', 'ic', '0');
add_block(L.dtc, [S4 '/ok to double'], 'OutDataTypeStr', 'double');
add_block(L.buffer, [S4 '/packet flags']);
t9a_set([S4 '/packet flags'], 'N', 'N_fft/N_pkt', 'V', '0', 'ic', '1');
add_block(L.mfun, [S4 '/Mean removal']);
t9a_code([S4 '/Mean removal'], {'function y = fcn(x)'; 'y = x - mean(x);'}, {});
add_block(L.const, [S4 '/Hann coefficients'], 'Value', 'hann_win', 'SampleTime', 'T_frame*N_fft/N_pkt');
add_block(L.prod, [S4 '/Hann window'], 'Multiplication', 'Element-wise(.*)');
add_block(L.fft, [S4 '/FFT 1024 (arm_rfft_fast_f32)']);
add_block(L.mathf, [S4 '/|X|^2'], 'Operator', 'magnitude^2');
add_block(L.mfun, [S4 '/Peak, no-target test, speed']);
t9a_code([S4 '/Peak, no-target test, speed'], {
 'function [pkt, P, f_hz, v_kmh, status] = fcn(X2, flags, Fs_adc, N_fft, f_min, f_max, snr_min_dB, amp_min_V, use_interp, use_notarget, f0, c0, max_bad)'
 'persistent seq'
 'if isempty(seq); seq = 0; end'
 'P = X2(1:N_fft/2 + 1);'
 '[f_hz, v_kmh, status] = t9a_peak_speed(P, Fs_adc, N_fft, f_min, f_max, snr_min_dB, amp_min_V, use_interp, use_notarget, f0, c0, sum(flags > 0.5) >= numel(flags) - max_bad);'
 'pkt = t9a_pack_result(seq, status, f_hz, v_kmh);'
 'seq = mod(seq + 1, 256);'}, {'Fs_adc','N_fft','f_min','f_max','snr_min_dB','amp_min_V','use_interp','use_notarget','f0','c0','max_bad'});
add_block(L.term, [S4 '/t1']); add_block(L.term, [S4 '/t2']); add_block(L.term, [S4 '/t3']);
t9a_wire(S4, {'rx_bytes/1','USART2 RX: check + unpack/1';
 'USART2 RX: check + unpack/1','ADC frame 1024/1'; 'USART2 RX: check + unpack/2','ok to double/1'; 'ok to double/1','packet flags/1';
 'USART2 RX: check + unpack/3','pkt_err/1'; 'USART2 RX: check + unpack/1','adc_V/1';
 'ADC frame 1024/1','Mean removal/1'; 'Mean removal/1','Hann window/1'; 'Hann coefficients/1','Hann window/2'; 'Hann window/1','FFT 1024 (arm_rfft_fast_f32)/1';
 'FFT 1024 (arm_rfft_fast_f32)/1','|X|^2/1'; '|X|^2/1','Peak, no-target test, speed/1'; 'packet flags/1','Peak, no-target test, speed/2';
 'Peak, no-target test, speed/1','result_pkt/1'; 'Peak, no-target test, speed/2','P/1';
 'Peak, no-target test, speed/3','t1/1'; 'Peak, no-target test, speed/4','t2/1'; 'Peak, no-target test, speed/5','t3/1'});

%% Subsystem 5: UART STM32 to PC and decode
S5 = t9a_sub(mdl, 'UART STM32 to PC', L, {'result_pkt'}, {'f_hz','v_kmh','status'});
add_block(L.mfun, [S5 '/115200 baud 8N1 line']);
t9a_code([S5 '/115200 baud 8N1 line'], {'function [rx, nerr] = fcn(tx, ber)'; 'u = rand(10*numel(tx), 1);'; '[rx, nerr] = t9a_uart_channel(tx, u, ber);'}, {'ber'});
add_block(L.mfun, [S5 '/PC decode']);
t9a_code([S5 '/PC decode'], {'function [f_hz, v_kmh, status] = fcn(pkt)'; '[f_hz, v_kmh, status, ~] = t9a_unpack_result(pkt);'}, {});
add_block(L.term, [S5 '/t1']);
t9a_wire(S5, {'result_pkt/1','115200 baud 8N1 line/1';
 '115200 baud 8N1 line/1','PC decode/1'; '115200 baud 8N1 line/2','t1/1';
 'PC decode/1','f_hz/1'; 'PC decode/2','v_kmh/1'; 'PC decode/3','status/1'});

%% Top level wiring, displays and logging
t9a_line(mdl, 'Car target and HB100 radar/1', 'Analogue front end and ADC/1');
t9a_line(mdl, 'Analogue front end and ADC/1', 'UART PC to STM32/1');
t9a_line(mdl, 'UART PC to STM32/1', 'STM32 firmware model/1');
t9a_line(mdl, 'STM32 firmware model/1', 'UART STM32 to PC/1');
logs = {'Car target and HB100 radar/2','log_vrad'; 'Car target and HB100 radar/3','log_range'; 'Car target and HB100 radar/4','log_ftrue';
        'Analogue front end and ADC/1','log_adc'; 'STM32 firmware model/2','log_P'; 'STM32 firmware model/3','log_pkterr';
        'UART STM32 to PC/1','log_fmeas'; 'UART STM32 to PC/2','log_vmeas'; 'UART STM32 to PC/3','log_status'};
for k = 1:size(logs, 1)
    b = [mdl '/' logs{k, 2}];
    add_block(L.tows, b, 'VariableName', logs{k, 2}, 'SaveFormat', 'Timeseries');
    t9a_line(mdl, logs{k, 1}, [logs{k, 2} '/1']);
end
add_block(L.disp, [mdl '/LCD speed (kmh)']); t9a_line(mdl, 'UART STM32 to PC/2', 'LCD speed (kmh)/1');
add_block(L.disp, [mdl '/LCD: Doppler (Hz)']); t9a_line(mdl, 'UART STM32 to PC/1', 'LCD: Doppler (Hz)/1');
add_block(L.disp, [mdl '/Bad packets at STM32']); t9a_line(mdl, 'STM32 firmware model/3', 'Bad packets at STM32/1');
add_block(L.scope, [mdl '/Speed: true vs STM32']);
set_param([mdl '/Speed: true vs STM32'], 'NumInputPorts', '2');
t9a_line(mdl, 'Car target and HB100 radar/2', 'Speed: true vs STM32/1');
t9a_line(mdl, 'UART STM32 to PC/2', 'Speed: true vs STM32/2');
add_block(L.scope, [mdl '/ADC samples at STM32 (V)']);
t9a_line(mdl, 'STM32 firmware model/4', 'ADC samples at STM32 (V)/1');
add_block(L.term, [mdl '/t_bytes']); t9a_line(mdl, 'UART PC to STM32/2', 't_bytes/1');
for s = {S1, S2, S3, S4, S5, mdl}
    try; Simulink.BlockDiagram.arrangeSystem(s{1}); catch; end
end
% colour code the subsystems by function
t9a_try(@() set_param(S1, 'BackgroundColor', '[0.80 0.90 1.00]'));   % radar (Phased Array)
t9a_try(@() set_param(S2, 'BackgroundColor', '[1.00 0.90 0.75]'));   % analogue PCB + ADC
t9a_try(@() set_param(S3, 'BackgroundColor', 'lightBlue'));
t9a_try(@() set_param(S5, 'BackgroundColor', 'lightBlue'));
t9a_try(@() set_param(S4, 'BackgroundColor', '[0.80 1.00 0.80]'));   % STM32 firmware
% name the main signals
t9a_name(S1, 'IF + receiver noise', 1, 'IF (V)');
t9a_name(S2, 'Band-pass x5.6, bias, ADC', 1, 'ADC code (12-bit)');
t9a_name(S3, 'Pack frame + CRC16', 1, 'TX bytes (262)');
t9a_name(S4, 'ADC frame 1024', 1, '1024 samples (V)');
t9a_name(S4, 'FFT 1024 (arm_rfft_fast_f32)', 1, 'X(k)');
t9a_name(S4, 'Peak, no-target test, speed', 1, 'result packet (10 bytes)');
% notes on the diagrams
t9a_note(mdl, sprintf(['EEEE2072 Group 19, Task 9a (optional): Simulink Doppler radar system with UART link to the STM32\n' ...
    'Car + HB100 CW radar (Phased Array System Toolbox) -> PCB front end and 12-bit ADC -> UART 115200 8N1, CRC-16 packets ->\n' ...
    'STM32 firmware model (DSP System Toolbox Buffer + FFT, same steps as processing.c) -> result packet over UART -> PC display.\n' ...
    'Parameters: task9a_params.m (loaded automatically).  Test scenarios and figures: run_task9a.m.  Author: Benedict Ngai En De.']), [20 -110]);
t9a_note(S1, sprintf(['CW carrier -> Transmitter -> two-way Free Space (positions and velocities of radar and car) -> Radar Target (RCS)\n' ...
    '-> mixer with the LO (conj of carrier) gives exp(j2*pi*fd*t); real part = HB100 IF output. Doppler fd = 2*v*f0/c.']), [20 -80]);
t9a_note(S2, sprintf(['Week 1 ADC channel: band-pass stage R1 C1 R2 C2 (fL 194 Hz, fH 589 Hz) and x5.6 stage, bilinear transform at 20 kHz,\n' ...
    '1.65 V bias, 0.1 to 3.2 V output swing. ADC: TIM6 rate 5 kHz, no anti-alias filter, 12-bit (0 to 3.3 V).']), [20 -80]);
t9a_note(S3, sprintf(['Packet: AA 55 | seq | len=128 | 128 x uint16 LE | CRC-16/CCITT. 262 bytes per 25.6 ms = 88.8 %% of 115200 baud 8N1.\n' ...
    'Line: each of the 10 bits per byte flips with probability ber; a flipped start or stop bit is a framing error.']), [20 -80]);
t9a_note(S4, sprintf(['STM32 model of week_2_3 processing.c: mean removal, Hann 0.5-0.5cos(2*pi*i/(N-1)), 1024-point FFT, largest bin k = 1..511.\n' ...
    'fw_mode = 1 adds Gaussian interpolation and a no-target test (12 dB, 10 mV). crc_check: 0 none, 1 drop frame, 2 conceal bad packets.']), [20 -80]);
t9a_note(S5, sprintf('Result packet: A5 5A | seq | status | f x 10 | v x 100 | CRC-16. Status: 0 target, 1 no target, 2 frame lost, 3 packet rejected.'), [20 -60]);
set_param(mdl, 'PreLoadFcn', sprintf('%% load parameters when the model is opened\naddpath(fileparts(which(''Task9a_DopplerRadar_UART'')));\ntask9a_params;'));
set_param(mdl, 'InitFcn', 'if ~exist(''Fs_rf'', ''var''); task9a_params; end');
set_param(mdl, 'Description', 'EEEE2072 Group 19 Task 9a: HB100 Doppler radar and car target (Phased Array System Toolbox), PCB front end and ADC, UART link to a simulated STM32 running the FFT firmware, results returned over UART.');
save_system(mdl, fullfile(here, [mdl '.slx']));
fprintf('built %s\n', mdl);

%% ---------------- helpers ----------------
function p = t9a_lib(lib, name)
b = find_system(lib, 'LookUnderMasks', 'all', 'FollowLinks', 'on', 'Type', 'Block', 'Name', name);
if isempty(b); error('Block "%s" not found in %s', name, lib); end
[~, i] = min(cellfun(@numel, b)); p = b{i};
end

function S = t9a_sub(mdl, name, L, ins, outs)
S = [mdl '/' name];
add_block(L.sub, S);
delete_line(S, 'In1/1', 'Out1/1'); delete_block([S '/In1']); delete_block([S '/Out1']);
for k = 1:numel(ins); add_block(L.in, [S '/' ins{k}], 'Port', num2str(k)); end
for k = 1:numel(outs); add_block(L.out, [S '/' outs{k}], 'Port', num2str(k)); end
end

function t9a_set(blk, varargin)
for k = 1:2:numel(varargin)
    try
        set_param(blk, varargin{k}, varargin{k + 1});
    catch ME
        warning('t9a:param', '%s: %s not set (%s)', blk, varargin{k}, ME.message);
    end
end
end

function t9a_code(blk, lines, params)
rt = sfroot;
ch = rt.find('-isa', 'Stateflow.EMChart', 'Path', blk);
ch.Script = strjoin(lines, newline);
for k = 1:numel(params)
    d = ch.find('-isa', 'Stateflow.Data', 'Name', params{k});
    d.Scope = 'Parameter';
    d.Tunable = false;   % sizes depend on these, so fix them at compile time
end
end

function t9a_wire(S, pairs)
for k = 1:size(pairs, 1); t9a_line(S, pairs{k, 1}, pairs{k, 2}); end
end

function t9a_line(S, a, b)
add_line(S, a, b, 'autorouting', 'smart');
end

function t9a_try(f)
try; f(); catch ME; warning('t9a:try', '%s', ME.message); end
end

function t9a_note(sys, txt, xy)
try
    a = Simulink.Annotation([sys '/note']);
    a.Text = txt;
    a.Position = [xy(1) xy(2) xy(1) + 900 xy(2) + 60];
    a.FontSize = 11; a.HorizontalAlignment = 'left';
catch ME
    warning('t9a:note', '%s', ME.message);
end
end

function t9a_name(sys, blk, port, name)
try
    ph = get_param([sys '/' blk], 'PortHandles');
    l = get_param(ph.Outport(port), 'Line');
    if l > 0; set_param(l, 'Name', name); end
catch ME
    warning('t9a:name', '%s', ME.message);
end
end
