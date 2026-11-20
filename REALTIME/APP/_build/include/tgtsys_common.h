#ifndef _TGTSYS_COMMON_H_
#define _TGTSYS_COMMON_H_


#define ENABLE      0x01u   /* Kanal ist auf dem Zielsystem vorhanden und wird geoeffnet */
#define DISABLE     0x00u
#define DECODE      0x02u   /* empfangene Frames dekodieren (DBC) */
#define ENCODE      0x04u   /* Frames aus dem Modell kodieren und senden (DBC) */
#define PASS        0x08u   /* Rohframes unveraendert durchreichen (ohne DBC) */
#define CAN         0x10u   /* Normal CAN */
#define CANFD       0x20u   /* CANFD */
#define BAUD_1M     0x40u
#define BAUD_500K   0x80u
#define BAUD_5M     0x100u

#define CONFIG(flags)                   (flags)

#define MABY_CONFIG_HAS(cfg, flag)      ((((cfg) + 0u) & (flag)) != 0u)

#define MABY_CONFIG_ENABLED(cfg)        MABY_CONFIG_HAS(cfg, ENABLE)
#define MABY_CONFIG_DECODE(cfg)         MABY_CONFIG_HAS(cfg, DECODE)
#define MABY_CONFIG_ENCODE(cfg)         MABY_CONFIG_HAS(cfg, ENCODE)
#define MABY_CONFIG_PASS(cfg)           MABY_CONFIG_HAS(cfg, PASS)
#define MABY_CONFIG_CAN(cfg)            MABY_CONFIG_HAS(cfg, CAN)
#define MABY_CONFIG_CANFD(cfg)          MABY_CONFIG_HAS(cfg, CANFD)
#define MABY_CONFIG_BAUD(cfg)           (MABY_CONFIG_HAS(cfg, BAUD_5M)   ? 5000000u : \
                                         MABY_CONFIG_HAS(cfg, BAUD_1M)   ? 1000000u : \
                                         MABY_CONFIG_HAS(cfg, BAUD_500K) ?  500000u : 0u)

#endif
