#include "maby_can_map.h"

/* Auf dem MABY_LP_Adapter sind nur die Transceiver CAN1, CAN2 und CAN6 des MABY_Controller verdrahtet. */
int maby_can_map(int input) {
    int ret = -1;
    switch (input)
    {
        case 2: ret = 7; break;   /* Transceiver CAN1 */
        case 3: ret = 6; break;   /* Transceiver CAN2 */
        case 6: ret = 4; break;   /* Transceiver CAN6, interner Bus zum CM4 */
        default: break;
    }
    return ret;
}
