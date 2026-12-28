#ifndef _MABY_CLI_PARSE_H_
#define _MABY_CLI_PARSE_H_

#include "maby_cli.h"


MABY_RET maby_cli_parse_can(const char* arg, MABY_CLI_OPTION* out);
MABY_RET maby_cli_parse_canfd(const char* arg, MABY_CLI_OPTION* out);
MABY_RET maby_cli_parse_ip(const char* arg, MABY_CLI_OPTION* out);
MABY_RET maby_cli_parse_port(const char* arg, MABY_CLI_OPTION* out);
MABY_RET maby_cli_parse_verbose_level(const char* arg, MABY_CLI_OPTION* out);
MABY_RET maby_cli_parse_xcp(const char* arg, MABY_CLI_OPTION* out);
MABY_RET maby_cli_parse_perf(const char* arg, MABY_CLI_OPTION* out);

#endif
