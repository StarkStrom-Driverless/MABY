# Software-in-the-Loop: die Echtzeit-Software (REALTIME, Linux-Emulation) mit dem Modellcode, den
# MATLAB/Simulink erzeugt hat (_BUILD/gen/linux aus build_libs und model_build),
# als XCP-Slave auf vcan (CAN FD auf can6, IDs 0x7F0/0x7F1).
# Build-Kontext: REALTIME (siehe docker-compose.yml in diesem Ordner).
FROM ubuntu:24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential cmake python3 binutils gdb iproute2 can-utils ca-certificates \
    && rm -rf /var/lib/apt/lists/*

COPY . /src/REALTIME/
# MATLAB-Header, die der generierte Code braucht (rtw_continuous.h …), vom Mac kopiert mit
# copy_matlab_headers.sh – liegen nicht im Git (Lizenz MathWorks)
RUN mkdir -p /opt/matlab/simulink /opt/sil \
 && mv /src/REALTIME/TOOLS/SIL/matlab_include /opt/matlab/simulink/include \
 && cp /src/REALTIME/TOOLS/SIL/fill_a2l.py /src/REALTIME/TOOLS/SIL/start.sh /opt/sil/ \
 && cp -r /src/REALTIME/TOOLS/SIL/patches /opt/sil/

WORKDIR /src/REALTIME
RUN test -f _BUILD/gen/linux/model_ert_rtw/model.c || { echo "Kein Modellcode: in MATLAB build_libs und model_build ausführen (siehe REALTIME/README.md)"; exit 1; }
# Fehler in XCPlite (Adressmodus AXSDD) für die 64-Bit-Emulation korrigieren, siehe patches/
RUN python3 /opt/sil/patches/fix_axsdd_daq_base.py COMMON/maby_xcp/xcplite/xcplite.c
RUN rm -rf _BUILD/linux && cmake -S . -B _BUILD/linux/linux -DTGTSYS=linux -DMATLAB_ROOT=/opt/matlab
RUN cmake --build _BUILD/linux/linux -j
# A2L von Simulink hat keine Adressen (auf dem Mac gibt es keine Linux-ELF) -> aus der ELF eintragen
RUN python3 /opt/sil/fill_a2l.py _BUILD/linux/linux/maby _BUILD/gen/linux/model_ert_rtw/model.a2l /opt/sil/maby.a2l \
 && chmod +x /opt/sil/start.sh

CMD ["/opt/sil/start.sh"]
