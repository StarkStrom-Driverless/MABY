# Experiment 1: measurement commands

Timer wake-up latency on the Raspberry Pi 4 under memory load, always with
CPU isolation (cores 2 and 3 isolated, the measured task on core 2).
3 kernels × 4 load levels = 12 measurements of 10 minutes each.

Login on every image: `root` / `maby2026`. All images boot with CPU isolation
on; check with `cat /proc/cmdline` (must contain `isolcpus=2,3`).

## Procedure for each measurement

1. **Pi, terminal B:** start the load (skip for memrate 0).
2. Wait about 10 s.
3. **Pi, terminal A:** start the measurement. It runs 10 minutes and prints
   the `perf` counters at the end.
4. **PC, repository root (`/home/maximilian/Git/MABY`):** copy the histogram
   file into `DOC/MP2/results/hist/`.
5. Add a row to `DOC/MP2/results/exp1.csv` with the `perf` counts and the
   histogram file name (min/avg/max are read from the histogram file).
6. Regenerate tables and plots and rebuild the paper:

   ```bash
   python3 DOC/sphinx/eval/evaluate.py --csv DOC/MP2/results/exp1.csv -o DOC/MP2/results
   ```

## Flashing

Find the SD card with `lsblk` and replace `/dev/sdX` (the whole card, not a
partition). `dd` overwrites the target without asking.

```bash
IMG=/home/maximilian/Git/MABY/LINUX_RT
# PREEMPT_RT, 192.168.10.68
bzcat $IMG/LINUX_RT_PI4/build/tmp/deploy/images/raspberrypi4-64/maby-image-rt-raspberrypi4-64.rootfs-20261117165823.wic.bz2 | sudo dd of=/dev/sdX bs=4M status=progress conv=fsync
# Standard Linux, 192.168.10.71
bzcat $IMG/LINUX_STD_PI4/build/tmp/deploy/images/raspberrypi4-64/maby-image-std-raspberrypi4-64.rootfs-20261117165826.wic.bz2 | sudo dd of=/dev/sdX bs=4M status=progress conv=fsync
# Xenomai, 192.168.10.69
bzcat $IMG/LINUX_XENO_PI4/build/tmp/deploy/images/raspberrypi4-64/maby-image-xeno-raspberrypi4-64.rootfs-20261117165822.wic.bz2 | sudo dd of=/dev/sdX bs=4M status=progress conv=fsync
```

If `ssh` complains about a changed host key after flashing:
`ssh-keygen -R 192.168.10.<ip>`.

## Load (terminal B)

```bash
stress-ng --memrate 1 --memrate-bytes 256M --timeout 11m   # memrate 1
stress-ng --memrate 2 --memrate-bytes 256M --timeout 11m   # memrate 2
stress-ng --memrate 3 --memrate-bytes 256M --timeout 11m   # memrate 3
```

## PREEMPT_RT (`192.168.10.68`)

| # | memrate | Terminal A (Pi) | Copy (PC) | Done |
|---|---|---|---|---|
| 1 | 0 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m --histogram=10000 --histfile=/home/root/rt_iso_m0.txt` | `scp root@192.168.10.68:/home/root/rt_iso_m0.txt DOC/MP2/results/hist/` | ✔ |
| 2 | 1 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m --histogram=10000 --histfile=/home/root/rt_iso_m1.txt` | `scp root@192.168.10.68:/home/root/rt_iso_m1.txt DOC/MP2/results/hist/` | ✔ |
| 3 | 2 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m --histogram=10000 --histfile=/home/root/rt_iso_m2.txt` | `scp root@192.168.10.68:/home/root/rt_iso_m2.txt DOC/MP2/results/hist/` | ✔ |
| 4 | 3 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m --histogram=10000 --histfile=/home/root/rt_iso_m3.txt` | `scp root@192.168.10.68:/home/root/rt_iso_m3.txt DOC/MP2/results/hist/` | ✔ |

## Standard Linux (`192.168.10.71`)

| # | memrate | Terminal A (Pi) | Copy (PC) | Done |
|---|---|---|---|---|
| 5 | 0 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m --histogram=10000 --histfile=/home/root/std_iso_m0.txt` | `scp root@192.168.10.71:/home/root/std_iso_m0.txt DOC/MP2/results/hist/` | ✔ |
| 6 | 1 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m --histogram=10000 --histfile=/home/root/std_iso_m1.txt` | `scp root@192.168.10.71:/home/root/std_iso_m1.txt DOC/MP2/results/hist/` | ✔ |
| 7 | 2 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m --histogram=10000 --histfile=/home/root/std_iso_m2.txt` | `scp root@192.168.10.71:/home/root/std_iso_m2.txt DOC/MP2/results/hist/` | ✔ |
| 8 | 3 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m --histogram=10000 --histfile=/home/root/std_iso_m3.txt` | `scp root@192.168.10.71:/home/root/std_iso_m3.txt DOC/MP2/results/hist/` | ✔ |

## Xenomai (`192.168.10.69`)

`latency` replaces `cyclictest`; the load commands are the same.

| # | memrate | Terminal A (Pi) | Copy (PC) | Done |
|---|---|---|---|---|
| 9 | 0 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- latency -t0 -p 1000 -T 600 -c 2 -P 99 -q -g /home/root/xeno_iso_m0.txt` | `scp root@192.168.10.69:/home/root/xeno_iso_m0.txt DOC/MP2/results/hist/` | ✔ |
| 10 | 1 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- latency -t0 -p 1000 -T 600 -c 2 -P 99 -q -g /home/root/xeno_iso_m1.txt` | `scp root@192.168.10.69:/home/root/xeno_iso_m1.txt DOC/MP2/results/hist/` | ✔ |
| 11 | 2 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- latency -t0 -p 1000 -T 600 -c 2 -P 99 -q -g /home/root/xeno_iso_m2.txt` | `scp root@192.168.10.69:/home/root/xeno_iso_m2.txt DOC/MP2/results/hist/` | ✔ |
| 12 | 3 | `perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- latency -t0 -p 1000 -T 600 -c 2 -P 99 -q -g /home/root/xeno_iso_m3.txt` | `scp root@192.168.10.69:/home/root/xeno_iso_m3.txt DOC/MP2/results/hist/` | ✔ |

## Options

- `cyclictest`: `-m` lock memory, `-q` print only at the end, `-p 99`
  priority, `-t 1` one thread, `-a 2` on core 2, `-i 1000` period 1000 µs,
  `-D 10m` duration, `--histogram=10000` 1 µs buckets up to 10 ms,
  `--histfile` histogram file.
- `latency`: `-t0` user-space task, `-p 1000` period 1000 µs, `-T 600`
  duration in s, `-c 2` core 2, `-P 99` priority, `-q` print only at the
  end, `-g` histogram file (1 µs buckets, every wake-up).
- `perf stat -C 2`: counts on core 2 while the command runs. Events of the
  Cortex-A72: `r03` L1D_CACHE_REFILL, `r04` L1D_CACHE, `r16` L2D_CACHE,
  `r17` L2D_CACHE_REFILL.
- `stress-ng --memrate N`: N workers reading and writing a 256 MB buffer at
  the maximum rate (far larger than the 1 MB L2 cache).

## Reading a histogram file

Each line of a `cyclictest` histogram is `<latency in µs> <number of
wake-ups>`; the end of the file has min, avg and max. Only the non-empty
buckets:

```bash
grep -v '^#' DOC/MP2/results/hist/rt_iso_m0.txt | awk '$2 > 0 { printf "%5d us  %8d\n", $1, $2 }'
```
