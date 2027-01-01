"""Linux. Pass a WAV file containing speech and its language code."""
import os, statistics, subprocess, sys, time, wave
with wave.open(sys.argv[1]) as audio:
    duration = audio.getnframes() / audio.getframerate()
times, peaks = [], []
for _ in range(5):
    start = time.monotonic()
    process = subprocess.Popen(['build/glas','--file',sys.argv[2],sys.argv[1]], stdout=subprocess.DEVNULL)
    _, status, usage = os.wait4(process.pid, 0)
    process.returncode = os.waitstatus_to_exitcode(status)
    if process.returncode:
        sys.exit(process.returncode)
    times.append(time.monotonic()-start)
    peaks.append(usage.ru_maxrss/1024)
median = statistics.median(times)
print(f'{duration:.3f}s audio, {median:.3f}s median, {duration/median:.2f}x real time, {max(peaks):.1f} MiB peak RSS')
