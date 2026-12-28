#ifndef _MABY_CLI_H_
#define _MABY_CLI_H_

#include "maby_common.h"


typedef enum {
  MABY_CLI_OPTION_NONE,
  MABY_CLI_OPTION_CAN,
  MABY_CLI_OPTION_CANFD,
  MABY_CLI_OPTION_DEST_IP,
  MABY_CLI_OPTION_DEST_PORT,
  MABY_CLI_OPTION_HOST_PORT,
  MABY_CLI_OPTION_VERBOSE_LEVEL,
  MABY_CLI_OPTION_XCP,
  MABY_CLI_OPTION_PERF,
} MABY_CLI_OPTION_T;

typedef struct {
  uint8_t channel;
  uint32_t baudrate;
  uint32_t data_baudrate;
  bool decode;
  bool encode;
  bool pass;
} MABY_CLI_OPTION_CAN_T;

typedef struct {
  uint8_t channel;
  bool flash;
} MABY_CLI_OPTION_XCP_T;

typedef union {
  MABY_CLI_OPTION_CAN_T can;
  uint8_t ip[4];
  uint16_t port;
  uint8_t verbose_level;
  MABY_CLI_OPTION_XCP_T xcp;
} MABY_CLI_OPTION;

typedef struct MABY_CLI_OPTION_NODE MABY_CLI_OPTION_NODE;

struct MABY_CLI_OPTION_NODE {
  MABY_CLI_OPTION option;
  MABY_CLI_OPTION_T type;
  MABY_CLI_OPTION_NODE* next;
};

typedef struct {
  MABY_CLI_OPTION_NODE* nodes;
  MABY_CLI_OPTION_NODE** tail;
} MABY_CLI_HDL;

MABY_CLI_HDL* maby_cli_create(int argc, char** argv);
MABY_RET maby_cli_free(MABY_CLI_HDL* hdl);

const MABY_CLI_OPTION_NODE* maby_cli_next(const MABY_CLI_HDL* hdl, MABY_CLI_OPTION_T type, const MABY_CLI_OPTION_NODE* prev);
void maby_cli_print(MABY_CLI_HDL* hdl);

#endif
