# Shared Memory

```{todo}
Shared memory organisation, division into CAN/UDP/perf mon, synchronisation between processes or cores.
```

```{figure} /DOC/sphinx/img/Shared-Memory-Layout.drawio.svg
:width: 100%

Areas of the shared memory with writer and reader
```

```{figure} /DOC/sphinx/img/Embedded-shm-sequence-lock.drawio.svg
:width: 100%

Sequence lock with a successful read
```

```{figure} /DOC/sphinx/img/Embedded-shm-sequence-lock-fail.drawio.svg
:width: 100%

Sequence lock with a write access during the copy, the next call reads the new data
```
