% run_task9a.m  EEEE2072 Group 19, Task 9a
% Builds the model (if needed), runs the four test scenarios and saves the
% figures (figs\*.png) and results (task9a_results.csv, task9a_summary.txt).
here = fileparts(mfilename('fullpath')); cd(here);
task9a_params;
mdl = 'Task9a_DopplerRadar_UART';
if ~isfile(fullfile(here, [mdl '.slx'])); build_task9a_model; end
load_system(mdl);
figdir = fullfile(here, 'figs'); if ~exist(figdir, 'dir'); mkdir(figdir); end
sumf = fopen(fullfile(here, 'task9a_summary.txt'), 'w');
log1 = @(varargin) fprintf(sumf, varargin{:});
log1('Task 9a results, %s\nlink utilisation PC->STM32 = %.1f %%\n\n', datestr(now), 100*link_util);
rows = {};

%% 1. Fixed tones (same frequencies as report Table 7)
f_test = [256 480 512 1000];
for interp = [0 1]
    for f = f_test
        v = f*c0/(2*f0);  T = 1.0;
        in = t9a_scn(mdl, v, [10 + v*T; 0; 0], T, noise_mV, 0, 1, interp);
        out = sim(in);
        R = t9a_last(out);
        rows(end+1, :) = {'tone', interp, f, 3.6*v, R.f, R.v, R.status, noise_mV, 0, 1}; %#ok<SAGROW>
        log1('tone %4d Hz interp=%d: true %.2f km/h, read %.2f Hz = %.2f km/h, status %d\n', f, interp, 3.6*v, R.f, R.v, R.status);
        if f == 480 && interp == 0; out480 = out; end
    end
end
t9a_fig_spectrum(out480, Fs_adc, N_fft, figdir);

%% 2. Car passing the radar (accelerates to 60 km/h, cruises, brakes)
tt = (0:0.05:12)'; vk = 60/3.6;
vx = vk*min(tt/3, 1).*(tt <= 7) + vk*max(1 - (tt - 7)/3, 0).*(tt > 7);
for interp = [0 1]
    in = t9a_scn(mdl, [], [130; 3; 0], 12, noise_mV, 0, 1, interp);
    in = in.setVariable('tgt_vel', struct('time', tt, 'signals', struct('values', [-vx 0*vx 0*vx], 'dimensions', 3)));
    outs{interp + 1} = sim(in); %#ok<SAGROW>
end
t9a_fig_car(outs, tt, vx, v_limit_kmh, figdir);

%% 3. Faster than specified (aliasing above 2.5 kHz)
vk_list = [60 100 120 128 140 160 180 200 240];
os = zeros(numel(vk_list), 4);
for i = 1:numel(vk_list)
    v = vk_list(i)/3.6; T = 0.7;
    out = sim(t9a_scn(mdl, v, [10 + v*T; 0; 0], T, noise_mV, 0, 1, 0));
    R = t9a_last(out); ft = 2*v*f0/c0;
    os(i, :) = [vk_list(i) ft R.v R.status];
    rows(end+1, :) = {'overspeed', 0, ft, vk_list(i), R.f, R.v, R.status, noise_mV, 0, 1}; %#ok<SAGROW>
    log1('overspeed %3d km/h (%.0f Hz): read %.2f km/h status %d\n', vk_list(i), ft, R.v, R.status);
end
t9a_fig_overspeed(os, Fs_adc, f0, c0, f_max, figdir);

%% 4a. Detection range: car at 24.61 km/h (480 Hz) at increasing range, 5 mV rms IF noise
rg = [20 40 60 80 100 150 200 300];
for m = [0 1]
    ns = zeros(numel(rg), 4);
    for i = 1:numel(rg)
        v = 480*c0/(2*f0); T = 2.3;
        out = sim(t9a_scn(mdl, v, [rg(i) + v*T/2; 0; 0], T, noise_mV, 0, 1, m));
        [vt, vm, st] = t9a_frames(out);
        okr = st == 0 & abs(vm - vt) <= 0.5;      % correct reading
        bad = st == 0 & abs(vm - vt) > 0.5;       % wrong speed shown as valid
        ns(i, :) = [rg(i) mean(okr) mean(bad) mean(st == 1)];
        log1('range %3d m fw_mode=%d: correct %.0f %%, wrong %.0f %%, no target %.0f %%\n', rg(i), m, 100*ns(i,2), 100*ns(i,3), 100*ns(i,4));
    end
    nsall{m + 1} = ns; %#ok<SAGROW>
end
%% 4b. UART bit errors, with and without the CRC check
bers = [1e-5 1e-4 3e-4 1e-3];
us = zeros(numel(bers), 7);
for ci = [1 0 2]
    for i = 1:numel(bers)
        v = 480*c0/(2*f0); T = 41.2;                 % about 200 FFT frames
        % car shuttles between 20 m and 9.7 m at 24.61 km/h, so |f| stays 480 Hz and the level stays similar
        tk = (0:1.5:T + 1.5)'; tt2 = reshape([tk tk]', [], 1); tt2 = tt2(2:end-1);
        sg = (-1).^(0:numel(tk) - 2)'; vv = reshape([sg sg]', [], 1) * v;
        in_ = t9a_scn(mdl, [], [20; 0; 0], T, noise_mV, bers(i), ci, 0);
        in_ = in_.setVariable('tgt_vel', struct('time', tt2, 'signals', struct('values', [-vv 0*vv 0*vv], 'dimensions', 3)));
        out = sim(in_);
        [vt, vm, st] = t9a_frames(out);
        wrong = sum(st == 0 & abs(vm - vt) > 0.5);
        lost = sum(st >= 2); okf = sum(st == 0 & abs(vm - vt) <= 0.5);
        pe = t9a_get(out, 'log_pkterr'); pe = pe(end);
        us(i, :) = [bers(i) ci numel(st) okf lost wrong pe];
        log1('BER %.0e crc=%d: frames %d, correct %d, lost %d, wrong %d, bad packets %d\n', bers(i), ci, numel(st), okf, lost, wrong, pe);
        rows(end+1, :) = {'uart', 0, 480, 3.6*v, NaN, NaN, NaN, noise_mV, bers(i), ci}; %#ok<SAGROW>
    end
    usall{ci + 1} = us; %#ok<SAGROW>
end
t9a_fig_robust(nsall, usall, figdir);

%% 5. Amplitude threshold trade-off (improved processing): detection range against false alarms
R.amp = [0.0025 0.005 0.0075 0.010]; R.rng = [80 100 125 150 200];
R.pd = zeros(numel(R.amp), numel(R.rng)); R.pfa = zeros(1, numel(R.amp));
for a = 1:numel(R.amp)
    v = 480*c0/(2*f0);
    in_ = t9a_scn(mdl, 0, [900; 0; 0], 20.6, noise_mV, 0, 1, 1);          % no target in range: noise only
    in_ = in_.setVariable('amp_min_V', R.amp(a));
    out = sim(in_); st = t9a_get(out, 'log_status'); st = st(3:end);
    R.pfa(a) = mean(st == 0);
    for g = 1:numel(R.rng)
        T = 2.3;
        in_ = t9a_scn(mdl, v, [R.rng(g) + v*T/2; 0; 0], T, noise_mV, 0, 1, 1);
        in_ = in_.setVariable('amp_min_V', R.amp(a));
        out = sim(in_);
        [vt, vm, st] = t9a_frames(out);
        R.pd(a, g) = mean(st == 0 & abs(vm - vt) <= 0.5);
    end
    log1('threshold %.1f mV: false alarms %.0f %% (%d frames); correct at %s m: %s %%\n', 1000*R.amp(a), 100*R.pfa(a), numel(st), mat2str(R.rng), mat2str(round(100*R.pd(a, :))));
end
t9a_fig_roc(R, figdir);
save(fullfile(here, 'task9a_threshold.mat'), 'R');

%% Save
T = cell2table(rows, 'VariableNames', {'test','interp','f_true_Hz','v_true_kmh','f_read_Hz','v_read_kmh','status','noise_mV','ber','crc'});
writetable(T, fullfile(here, 'task9a_results.csv'));
fclose(sumf);
try
    open_system(mdl);
    print(['-s' mdl], '-dpng', '-r200', fullfile(figdir, 'model_top.png'));
    print(['-s' mdl], '-dsvg', fullfile(figdir, 'model_top.svg'));
    subs = {'Car target and HB100 radar','Analogue front end and ADC','UART PC to STM32','STM32 firmware model','UART STM32 to PC'};
    for k = 1:numel(subs)
        p = [mdl '/' subs{k}];
        if getSimulinkBlockHandle(p) > 0
            print(['-s' p], '-dpng', '-r200', fullfile(figdir, sprintf('model_sub%d.png', k)));
            print(['-s' p], '-dsvg', fullfile(figdir, sprintf('model_sub%d.svg', k)));
        end
    end
catch ME; disp(ME.message); end
save_system(mdl);
disp('run_task9a done');

%% ---------------- local functions ----------------
function in = t9a_scn(mdl, v, pos0, T, nmv, ber_, crc_, interp)
in = Simulink.SimulationInput(mdl);
in = in.setVariable('T_stop', T);
in = in.setVariable('tgt_pos0', pos0);
if ~isempty(v)
    in = in.setVariable('tgt_vel', struct('time', [0; 100], 'signals', struct('values', [-v 0 0; -v 0 0], 'dimensions', 3)));
end
in = in.setVariable('noise_mV', nmv);
in = in.setVariable('ber', ber_);
in = in.setVariable('crc_check', crc_);
in = in.setVariable('max_bad', 2*(crc_ == 2));
[fmn, fmx, ui, un] = t9a_fw_settings(interp, 5000/1024, 1024);
in = in.setVariable('fw_mode', interp);
in = in.setVariable('use_interp', ui); in = in.setVariable('use_notarget', un);
in = in.setVariable('f_min', fmn); in = in.setVariable('f_max', fmx);
in = in.setModelParameter('StopTime', 'T_stop');
end

function y = t9a_get(out, name)
s = out.get(name);
if isa(s, 'timeseries'); y = squeeze(s.Data); else; y = squeeze(s.signals.values); end
y = double(y(:));
end

function t = t9a_time(out, name)
s = out.get(name);
if isa(s, 'timeseries'); t = s.Time(:); else; t = s.time(:); end
end

function R = t9a_last(out)
f = t9a_get(out, 'log_fmeas'); v = t9a_get(out, 'log_vmeas'); s = t9a_get(out, 'log_status');
R.f = f(end); R.v = v(end); R.status = s(end);
end

function [vt, vm, st] = t9a_frames(out)
% skip the first two result frames (FFT buffer filling)
vm = t9a_get(out, 'log_vmeas'); st = t9a_get(out, 'log_status'); tm = t9a_time(out, 'log_vmeas');
vtr = t9a_get(out, 'log_vrad'); ttr = t9a_time(out, 'log_vrad');
vt = abs(interp1(ttr, vtr, tm - 0.1024 - 0.0256, 'linear', 'extrap'));
vm = vm(3:end); st = st(3:end); vt = vt(3:end);
end

function t9a_fig_spectrum(out, Fs, N, figdir)
P = out.get('log_P'); if isa(P, 'timeseries'); P = squeeze(P.Data); else; P = squeeze(P.signals.values); end
P = P(:, end); f = (0:numel(P) - 1)*Fs/N;
a = t9a_get(out, 'log_adc'); n = min(numel(a), 400);
fig = t9a_lightfig( 'Position', [100 100 900 600]);
subplot(2, 1, 1); plot((0:n - 1)/Fs*1e3, a(end - n + 1:end), '.-'); grid on;
xlabel('Time (ms)'); ylabel('ADC code'); title('ADC samples received by the STM32 over UART (480 Hz, 24.61 km/h)');
subplot(2, 1, 2); plot(f, 10*log10(P/max(P)), 'LineWidth', 1); grid on; xlim([0 Fs/2]);
xlabel('Frequency (Hz)'); ylabel('Power (dB, normalised)'); title('STM32 firmware model: 1024-point FFT with Hann window');
t9a_save(fig, figdir, 'fig_tone_480Hz_spectrum');
end

function t9a_fig_car(outs, tt, vx, vlim, figdir)
fig = t9a_lightfig( 'Position', [100 100 900 650]);
subplot(2, 1, 1); hold on; grid on;
plot(tt, 3.6*vx, 'k--', 'LineWidth', 1.2);
plot(t9a_time(outs{1}, 'log_vrad'), t9a_get(outs{1}, 'log_vrad'), 'Color', [0.5 0.5 0.5], 'LineWidth', 1.2);
st0 = t9a_get(outs{1}, 'log_status'); t0 = t9a_time(outs{1}, 'log_vmeas'); v0 = t9a_get(outs{1}, 'log_vmeas'); v0(st0 ~= 0) = NaN;
st1 = t9a_get(outs{2}, 'log_status'); t1 = t9a_time(outs{2}, 'log_vmeas'); v1 = t9a_get(outs{2}, 'log_vmeas'); v1(st1 ~= 0) = NaN;
stairs(t0, v0, 'b', 'LineWidth', 1.2); stairs(t1, v1, 'r', 'LineWidth', 1.2);
yline(vlim, 'm:', sprintf('%d km/h limit', vlim));
legend('Car speed', 'Radial speed seen by radar', 'Final firmware (processing.c)', 'Improved processing', 'Location', 'best');
ylabel('Speed (km/h)'); title('Car passing the HB100: speeds received back over UART');
subplot(2, 1, 2); hold on; grid on;
plot(t9a_time(outs{1}, 'log_range'), t9a_get(outs{1}, 'log_range'), 'k');
yyaxis right; stairs(t1, st1, 'r'); ylabel('Status (0 target, 1 none, 2 lost)'); ylim([-0.5 2.5]);
yyaxis left; ylabel('Range (m)'); xlabel('Time (s)');
t9a_save(fig, figdir, 'fig_car_pass');
end

function t9a_fig_overspeed(os, Fs, f0, c0, fmax, figdir)
vk = linspace(0, 250, 500); f = 2*(vk/3.6)*f0/c0;
fa = abs(f - Fs*round(f/Fs)); va = 3.6*fa*c0/(2*f0); va(fa > fmax) = NaN;
fig = t9a_lightfig( 'Position', [100 100 800 500]); hold on; grid on;
plot(vk, vk, 'k--'); plot(vk, va, 'Color', [0.6 0.6 0.6]);
h3 = plot(os(:, 1), os(:, 3), 'ro', 'MarkerFaceColor', 'r');
xline(3.6*(Fs/2)*c0/(2*f0), 'm:', 'Nyquist 2.5 kHz');
xlabel('True speed (km/h)'); ylabel('Reading shown as valid (km/h)');
legend({'Correct reading', 'Predicted alias', 'Model reading (final demo firmware)'}, 'Location', 'northwest');
title('Speeds faster than specified: ADC path aliasing');
t9a_save(fig, figdir, 'fig_overspeed');
end

function t9a_fig_robust(ns, usall, figdir)
fig = t9a_lightfig('Position', [100 100 1000 430]);
subplot(1, 2, 1); n0 = ns{1}; n1 = ns{2};
plot(n0(:,1), 100*n0(:,2), 'bo-', n0(:,1), 100*n0(:,3), 'bx--', n1(:,1), 100*n1(:,2), 'ro-', n1(:,1), 100*n1(:,3), 'rx--', n1(:,1), 100*n1(:,4), 'r:', 'LineWidth', 1.1); grid on;
xlabel('Range to car (m)'); ylabel('FFT frames (%)'); title('Car at 24.61 km/h, 5 mV rms noise');
legend('Final firmware: correct', 'Final firmware: wrong speed', 'Improved: correct', 'Improved: wrong speed', 'Improved: No target', 'Location', 'east');
subplot(1, 2, 2); u1 = usall{2}; u0 = usall{1}; u2 = usall{3};
p = logspace(-5.3, -2.7, 200); pk = 1 - (1 - p).^(10*262); res = (1 - p).^100;
drop = (1 - pk).^8 .* res;
conc = ((1 - pk).^8 + 8*pk.*(1 - pk).^7 + 28*pk.^2.*(1 - pk).^6) .* res;
nocrc = ((1 - p).^30).^8 .* res;            % sync and length bytes of each packet and the result packet must survive
semilogx(p, 100*drop, 'b-', p, 100*nocrc, 'r-', p, 100*conc, 'g-', 'LineWidth', 0.8); hold on;
semilogx(u1(:,1), 100*u1(:,4)./u1(:,3), 'bo', u0(:,1), 100*u0(:,4)./u0(:,3), 'r^', u2(:,1), 100*u2(:,4)./u2(:,3), 'gs', 'LineWidth', 1.3, 'MarkerSize', 7); grid on;
xlabel('UART bit error rate'); ylabel('Correct FFT frames (%)'); ylim([-3 103]);
legend('Predicted: CRC, drop frame', 'Predicted: no CRC', 'Predicted: CRC, conceal \leq 2', 'Model: CRC, drop frame', 'Model: no CRC', 'Model: CRC, conceal \leq 2', 'Location', 'southwest');
title('UART errors, 200 frames per point');
t9a_save(fig, figdir, 'fig_noise_uart');
end

function t9a_fig_roc(R, figdir)
fig = t9a_lightfig('Position', [100 100 760 430]); hold on; grid on;
cols = lines(size(R.pd, 1));
for i = 1:size(R.pd, 1)
    plot(R.rng, 100*R.pd(i, :), '-o', 'Color', cols(i,:), 'LineWidth', 1.2, ...
        'DisplayName', sprintf('%.1f mV threshold, false alarms %.0f %%', 1000*R.amp(i), 100*R.pfa(i)));
end
xlabel('Range to car (m)'); ylabel('Frames with a correct reading (%)'); ylim([-3 103]);
legend('Location', 'southwest'); title('Improved processing: detection against the amplitude threshold');
t9a_save(fig, figdir, 'fig_threshold');
end

function fig = t9a_lightfig(varargin)
fig = figure('Color', 'w', varargin{:});
try; theme(fig, 'light'); catch; end   % report figures stay white when MATLAB is in dark mode
end

function t9a_save(fig, figdir, name)
% PNG for quick viewing, SVG (vector) for the report
exportgraphics(fig, fullfile(figdir, [name '.png']), 'Resolution', 300);
print(fig, fullfile(figdir, [name '.svg']), '-dsvg', '-vector');
close(fig);
end
