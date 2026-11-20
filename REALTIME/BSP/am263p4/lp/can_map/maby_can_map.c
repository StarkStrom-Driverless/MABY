#include "maby_can_map.h"

int maby_can_map(int input) {
    int ret = -1;
    switch (input)
    {
        case 0: ret = 0; break;
        case 1: ret = 1; break;
        case 2: ret = 4; break;
        case 3: ret = 5; break;
        case 4: ret = 6; break;
        case 5: ret = 2; break;
        case 6: ret = 3; break;
        case 7: ret = 7; break;
        default: break;
    }
    return ret;
}