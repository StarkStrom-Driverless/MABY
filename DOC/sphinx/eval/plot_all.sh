#!/bin/sh
cd "$(dirname "$0")" || exit 1

run() {
    [ -f "data/$2.csv" ] && echo "$1=data/$2.csv" || echo "$1="
}

plot() {
    python3 plot_maby.py -o ../source/img "$@"
}

set -- \
    "$(run "Linux, Idle" maby_linux_idle)" \
    "$(run "Linux, memrate 1" maby_linux_memrate1)" \
    "$(run "Linux, memrate 2" maby_linux_memrate2)" \
    "$(run "Linux, Idle, no taskset" maby_linux_idle_no_taskset)" \
    "$(run "Linux, memrate 1, no taskset" maby_linux_memrate1_no_taskset)" \
    "$(run "Linux, memrate 2, no taskset" maby_linux_memrate2_no_taskset)" \
    "$(run "PREEMPT_RT, Idle" maby_rt_idle_10min)" \
    "$(run "PREEMPT_RT, memrate 1" maby_rt_memrate1)" \
    "$(run "PREEMPT_RT, memrate 2" maby_rt_memrate2)" \
    "$(run "PREEMPT_RT, Idle, no taskset" maby_rt_idle_no_taskset)" \
    "$(run "PREEMPT_RT, memrate 1, no taskset" maby_rt_memrate1_no_taskset)" \
    "$(run "PREEMPT_RT, memrate 2, no taskset" maby_rt_memrate2_no_taskset)" \
    "$(run "AM263P4, Idle" maby_am263p4)" \
    "$(run "AM263P4, CAN/ETH traffic" maby_am263p4_traffic)"

plot -n Eval-Linux "$1" "$2" "$3" "$4" "$5" "$6" &
plot -n Eval-PREEMPT-RT "$7" "$8" "$9" "${10}" "${11}" "${12}" &
plot -n Eval-AM263P4 "${13}" "${14}" &
plot -n Eval-All -c "$@" &
wait
