# Simulink Block Generators

```{todo}
Generators `gen_<lib>.py`, `build_libs.m`, board JSONs as input.
```

## Timer block

`maby_tim` outputs the current timer value as `uint32` in µs, the same unit and width as the
`timestamp` output of the CAN and Ethernet blocks. Both wrap around after about 71.6 minutes.

- **Differences:** subtract as `uint32` with *Saturate on integer overflow* switched off. The result stays correct
  across a wrap-around, as long as the real difference is shorter than 71.6 minutes.
- **AM263P4:** model, CAN and Ethernet core read the same hardware counter (RTI4, counter block 1, started by the model
  core). The current time minus a CAN timestamp is therefore the age of the message in µs, counted from the moment the
  CAN driver read the frame.
- **Linux:** the CAN drivers do not set the timestamp, so the `timestamp` output of the CAN blocks is not valid there.
