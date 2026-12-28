#include "maby_cli.h"
#include "maby_cli_priv.h"

#include "maby_common_makros.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef MABY_RET (*MABY_CLI_PARSE_FN)(const char* arg, MABY_CLI_OPTION* out);

typedef struct {
    const char* name;
    const char* usage;
    MABY_CLI_OPTION_T type;
    MABY_CLI_PARSE_FN parse;
} MABY_CLI_OPTION_DESC;

static const MABY_CLI_OPTION_DESC g_maby_cli_options[] = {
    { "--can-channel",   "<ch>:<baudrate>[:DEP]", MABY_CLI_OPTION_CAN,               maby_cli_parse_can  },
    { "--canfd-channel", "<ch>:<baudrate>:<data baudrate>[:DEP]", MABY_CLI_OPTION_CANFD, maby_cli_parse_canfd },
    { "--dest-ip",       "<a.b.c.d>",       MABY_CLI_OPTION_DEST_IP,           maby_cli_parse_ip   },
    { "--dest-port",     "<port>",          MABY_CLI_OPTION_DEST_PORT,         maby_cli_parse_port },
    { "--host-port",     "<port>",          MABY_CLI_OPTION_HOST_PORT,         maby_cli_parse_port },
    { "--verbose",       "<level, 0 - 4>",  MABY_CLI_OPTION_VERBOSE_LEVEL,     maby_cli_parse_verbose_level},
    { "--xcp",           "<channel>[:F]",   MABY_CLI_OPTION_XCP,               maby_cli_parse_xcp},
    { "--perf",          "<>",              MABY_CLI_OPTION_PERF,             maby_cli_parse_perf},
};

#define MABY_CLI_OPTION_COUNT (sizeof(g_maby_cli_options) / sizeof(g_maby_cli_options[0]))

static const MABY_CLI_OPTION_DESC* maby_cli_find_option(const char* name) {
    for (size_t i = 0; i < MABY_CLI_OPTION_COUNT; i++) {
        if (strcmp(name, g_maby_cli_options[i].name) == 0) return &g_maby_cli_options[i];
    }
    return NULL;
}

void maby_cli_print_help(void) {
    MABY_PRINT(MABY_LOG_INFO, "Options:");
    for (size_t i = 0; i < MABY_CLI_OPTION_COUNT; i++) {
        MABY_PRINT(MABY_LOG_INFO, "  %-16s %s", g_maby_cli_options[i].name, g_maby_cli_options[i].usage);
    }
}

void maby_cli_print(MABY_CLI_HDL* hdl) {
    if (hdl == NULL) return;

    struct MABY_CLI_OPTION_NODE* node;
    node = hdl->nodes;

    while(node != NULL) {
        switch(node->type) {
            case MABY_CLI_OPTION_CAN:
                MABY_PRINT(MABY_LOG_INFO, "MABY_CLI_OPTION_CAN");
                MABY_PRINT(MABY_LOG_INFO, "\t\tChannel: %u", node->option.can.channel);
                MABY_PRINT(MABY_LOG_INFO, "\t\tBaudrate: %d", node->option.can.baudrate);
                MABY_PRINT(MABY_LOG_INFO, "\t\tDecode: %d", node->option.can.decode);
                MABY_PRINT(MABY_LOG_INFO, "\t\tEncode: %d", node->option.can.encode);
                MABY_PRINT(MABY_LOG_INFO, "\t\tPass: %d", node->option.can.pass);
                break;

            case MABY_CLI_OPTION_CANFD:
                MABY_PRINT(MABY_LOG_INFO, "MABY_CLI_OPTION_CANFD");
                MABY_PRINT(MABY_LOG_INFO, "\t\tChannel: %u", node->option.can.channel);
                MABY_PRINT(MABY_LOG_INFO, "\t\tBaudrate: %d", node->option.can.baudrate);
                MABY_PRINT(MABY_LOG_INFO, "\t\tData Baudrate: %d", node->option.can.data_baudrate);
                MABY_PRINT(MABY_LOG_INFO, "\t\tDecode: %d", node->option.can.decode);
                MABY_PRINT(MABY_LOG_INFO, "\t\tEncode: %d", node->option.can.encode);
                MABY_PRINT(MABY_LOG_INFO, "\t\tPass: %d", node->option.can.pass);
                break;

            case MABY_CLI_OPTION_DEST_IP:
                MABY_PRINT(MABY_LOG_INFO, "MABY_CLI_OPTION_DEST_IP");
                MABY_PRINT(MABY_LOG_INFO, "\t\tIP: %d.%d.%d.%d", node->option.ip[0], node->option.ip[1], node->option.ip[2], node->option.ip[3]);
                break;

            case MABY_CLI_OPTION_DEST_PORT:
            case MABY_CLI_OPTION_HOST_PORT:
                MABY_PRINT(MABY_LOG_INFO, "MABY_CLI_OPTION_%s_PORT", (node->type) ? "DEST" : "HOST");
                MABY_PRINT(MABY_LOG_INFO, "\t\tPORT: %d", node->option.port);
                break;

            case MABY_CLI_OPTION_VERBOSE_LEVEL:
                MABY_PRINT(MABY_LOG_INFO, "MABY_CLI_OPTION_VERBOSE_LEVEL");
                MABY_PRINT(MABY_LOG_INFO, "\t\tLEVEL: %d", node->option.verbose_level);
                break;

            default: break;
                
                
        }
        node = node->next;
    }
}

MABY_CLI_HDL* maby_cli_create(int argc, char** argv) {
    MABY_CLI_HDL* hdl = maby_mem_calloc(sizeof(MABY_CLI_HDL));
    if (hdl == NULL) goto err_1;

    hdl->nodes = NULL;
    hdl->tail = &hdl->nodes;

    for (int i = 1; i < argc; i++) {
        const MABY_CLI_OPTION_DESC* desc = maby_cli_find_option(argv[i]);
        if (desc == NULL) {
            MABY_PRINT(MABY_LOG_ERROR, "Unknown option: %s", argv[i]);
            goto err_2;
        }

        if (i + 1 >= argc) {
            MABY_PRINT(MABY_LOG_ERROR, "Missing value for %s %s", desc->name, desc->usage);
            goto err_2;
        }

        MABY_CLI_OPTION_NODE* node = maby_mem_calloc(sizeof(MABY_CLI_OPTION_NODE));
        if (node == NULL) goto err_2;

        node->type = desc->type;
        node->next = NULL;

        if (desc->parse(argv[i + 1], &node->option) != MABY_OK) {
            MABY_PRINT(MABY_LOG_ERROR, "Invalid value for %s: %s (expected %s)", desc->name, argv[i + 1], desc->usage);
            maby_mem_free(node);
            goto err_2;
        }

        *hdl->tail = node;
        hdl->tail = &node->next;
        i++;
    }

    return hdl;

err_2:
    maby_cli_free(hdl);
    maby_cli_print_help();
err_1:
    return NULL;
}

MABY_RET maby_cli_free(MABY_CLI_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_CLI_OPTION_NODE* node = hdl->nodes;
    while (node != NULL) {
        MABY_CLI_OPTION_NODE* next = node->next;
        maby_mem_free(node);
        node = next;
    }

    maby_mem_free(hdl);
    return MABY_OK;
}

const MABY_CLI_OPTION_NODE* maby_cli_next(const MABY_CLI_HDL* hdl,
                                          MABY_CLI_OPTION_T type,
                                          const MABY_CLI_OPTION_NODE* prev) {
    if (hdl == NULL) return NULL;

    const MABY_CLI_OPTION_NODE* node = (prev == NULL) ? hdl->nodes : prev->next;
    while (node != NULL && node->type != type) node = node->next;

    return node;
}
