#ifndef _TGTSYS_COMMON_H_
#define _TGTSYS_COMMON_H_


#define ENABLE  0x01u   /* Kanal ist auf dem Zielsystem vorhanden und wird geoeffnet */
#define DECODE  0x02u   /* empfangene Frames dekodieren (DBC) */
#define ENCODE  0x04u   /* Frames aus dem Modell kodieren und senden (DBC) */
#define PASS    0x08u   /* Rohframes unveraendert durchreichen (ohne DBC) */
#define CAN     0x10u   /* Normal CAN */
#define CANFD   0x20u   /* CANFD */

#define CONFIG(flags)                   (flags)

#define MABY_CONFIG_HAS(cfg, flag)      ((((cfg) + 0u) & (flag)) != 0u)

#define MABY_CONFIG_ENABLED(cfg)        MABY_CONFIG_HAS(cfg, ENABLE)
#define MABY_CONFIG_DECODE(cfg)         MABY_CONFIG_HAS(cfg, DECODE)
#define MABY_CONFIG_ENCODE(cfg)         MABY_CONFIG_HAS(cfg, ENCODE)
#define MABY_CONFIG_PASS(cfg)           MABY_CONFIG_HAS(cfg, PASS)
#define MABY_CONFIG_CAN(cfg)            MABY_CONFIG_HAS(cfg, CAN)
#define MABY_CONFIG_CANFD(cfg)          MABY_CONFIG_HAS(cfg, CANFD)

#endif
