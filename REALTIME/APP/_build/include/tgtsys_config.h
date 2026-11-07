#ifndef _TGTSYS_CONFIG_H_
#define _TGTSYS_CONFIG_H_

#include "tgtsys_common.h"

#if defined(TGTSYS_LINUX)
    #include "tgtsys_linux.h"
#elif defined(TGTSYS_AM263P4)
    #include "tgtsys_am263p4.h"
#else
    #error "Kein TGTSYS gewaehlt (TGTSYS_LINUX / TGTSYS_AM263P4)"
#endif

#endif
