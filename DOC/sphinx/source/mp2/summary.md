# Summary

Embedded Linux has clear advantages, because it brings the complete Linux operating system with it. For strict timing requirements, however, the system is too large and too complex.

The evaluation also shows that the platform has to be selected with detailed knowledge of the hardware. Binding the program to one core with `taskset` is not enough on its own, because the cores still share the L2 cache and the memory bus. A clear effect can only be expected in combination with further measures such as cache partitioning, which the Raspberry Pi 4 does not support in hardware.

An alternative is a dual-kernel approach such as Xenomai. A small real-time kernel is placed in front of the Linux kernel. It receives every interrupt first and handles the high-priority tasks before Linux continues. However, the Xenomai ports depend on the platform again: there is a port for the Raspberry Pi 4, but not for the Raspberry Pi 5.
