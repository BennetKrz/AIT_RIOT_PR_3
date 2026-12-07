/*
 * SPDX-FileCopyrightText: 2015-2017 Ken Bannister
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     examples
 * @{
 *
 * @file
 * @brief       gcoap CLI support
 *
 * @author      Ken Bannister <kb2ma@runbox.com>
 * @author      Hauke Petersen <hauke.petersen@fu-berlin.de>
 *
 * @}
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "event/periodic_callback.h"
#include "event/thread.h"
#include "fmt.h"
#include "net/gcoap.h"
#include "net/utils.h"
#include "od.h"
#include "periph/rtc.h"
#include "shell.h"
#include "time_units.h"

#include "board.h"
#include "saul_reg.h"
#include "ztimer.h"

#include "server.h"
#include "service.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#if IS_USED(MODULE_GCOAP_DTLS)
#include "net/credman.h"
#include "net/dsm.h"
#include "tinydtls_keys.h"

/* Example credential tag for credman. Tag together with the credential type needs to be unique. */
#define GCOAP_DTLS_CREDENTIAL_TAG 10

static const uint8_t psk_id_0[] = PSK_DEFAULT_IDENTITY;
static const uint8_t psk_key_0[] = PSK_DEFAULT_KEY;
static const credman_credential_t credential = {
    .type = CREDMAN_TYPE_PSK,
    .tag = GCOAP_DTLS_CREDENTIAL_TAG,
    .params = {
        .psk = {
            .key = { .s = psk_key_0, .len = sizeof(psk_key_0) - 1, },
            .id = { .s = psk_id_0, .len = sizeof(psk_id_0) - 1, },
        }
    },
};
#endif

static ssize_t _encode_link(const coap_resource_t *resource, char *buf,
                            size_t maxlen, coap_link_encoder_ctx_t *context);
static ssize_t _stats_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx);
static ssize_t _riot_board_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len,
                                   coap_request_ctx_t *ctx);

/*
* Generic GET request handler for hardware ressources, accessed via saul
*
* The actual data is retrived via the corresponding saul handler, which is called before this function
* json_len < 0 -> device not found: responwse -> 4.04
*/
static ssize_t generic_get_request_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx, char* json, ssize_t json_len) {
    (void)ctx;
    if (json_len < 0) {
        return gcoap_response(pdu, buf, len, COAP_CODE_404);
    }

    gcoap_resp_init(pdu, buf, len, COAP_CODE_CONTENT);
    coap_opt_add_format(pdu, COAP_FORMAT_JSON);
    size_t resp_len = coap_opt_finish(pdu, COAP_OPT_FINISH_PAYLOAD);

    if ((size_t)json_len > pdu->payload_len) {
        return gcoap_response(pdu, buf, len, COAP_CODE_INTERNAL_SERVER_ERROR);
    }
    memcpy(pdu->payload, json, json_len);
    return resp_len + json_len;
}

/*
* Generic PUT request handler: responds with 2.04 if write was successfull, else 4.00
*/
static ssize_t generic_put_request_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, int res) {
    return gcoap_response(pdu, buf, len, (res < 0) ? COAP_CODE_BAD_REQUEST : COAP_CODE_CHANGED);
}

static bool _is_put(coap_pkt_t *pdu)
{
    return coap_get_code_detail(pdu) == COAP_METHOD_PUT;
}

/*
* Saul sensor handlers (GET)
*/
static ssize_t _saul_temp_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_temp(json));
}

static ssize_t _saul_hum_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_humidity(json));
}

static ssize_t _saul_press_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_pressure(json));
}

static ssize_t _saul_accel_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_acceleration(json));
}

static ssize_t _saul_gyro_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_gyroscope(json));
}

static ssize_t _saul_mag_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_magnetometer(json));
}

static ssize_t _saul_prox_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_proximity(json));
}

static ssize_t _saul_light_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_light(json));
}

static ssize_t _saul_voltage_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_voltage(json));
}

static ssize_t _saul_btn_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_button(json));
}

static ssize_t _saul_led_rgb_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    if (_is_put(pdu)) {
        return generic_put_request_handler(pdu, buf, len, set_led_rgb(pdu->payload, pdu->payload_len));
    }
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_led_rgb(json));
}

static ssize_t _saul_led_red_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    if (_is_put(pdu)) {
        return generic_put_request_handler(pdu, buf, len, set_led_red(pdu->payload, pdu->payload_len));
    }
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_led_red(json));
}

static ssize_t _saul_led_blue_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    if (_is_put(pdu)) {
        return generic_put_request_handler(pdu, buf, len, set_led_blue(pdu->payload, pdu->payload_len));
    }
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_led_blue(json));
}

/*
* Saul fallback handler for every other path below /saul (GET + PUT)
*
* /saul       GET: list of all SAUL devices with their id
* /saul/<id>  GET: read device <id>, PUT: write device <id>
*/
static ssize_t _saul_fallback_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    char uri[CONFIG_NANOCOAP_URI_MAX];
    coap_get_uri_path(pdu, uri);
    const char *rest = uri + strlen("/saul");

    /* /saul or /saul/ */
    if ((strcmp(rest, "") == 0) || (strcmp(rest, "/") == 0)) {
        if (_is_put(pdu)) {
            return gcoap_response(pdu, buf, len, COAP_CODE_METHOD_NOT_ALLOWED);
        }
        gcoap_resp_init(pdu, buf, len, COAP_CODE_CONTENT);
        coap_opt_add_format(pdu, COAP_FORMAT_JSON);
        size_t resp_len = coap_opt_finish(pdu, COAP_OPT_FINISH_PAYLOAD);
        ssize_t list_len = list_devices((char *)pdu->payload, pdu->payload_len);
        if (list_len < 0) {
            return gcoap_response(pdu, buf, len, COAP_CODE_INTERNAL_SERVER_ERROR);
        }
        return resp_len + list_len;
    }

    /* /saul/<id> */
    char *end;
    unsigned id = strtoul(rest + 1, &end, 10);
    if ((rest[0] != '/') || (end == rest + 1) || (*end != '\0')) {
        return gcoap_response(pdu, buf, len, COAP_CODE_404);
    }
    if (_is_put(pdu)) {
        return generic_put_request_handler(pdu, buf, len, set_device(id, pdu->payload, pdu->payload_len));
    }
    char json[SERVICE_JSON_BUF_SIZE];
    return generic_get_request_handler(pdu, buf, len, ctx, json, get_device(id, json));
}

/* CoAP resources. Must be sorted by path (ASCII order).
 * Exception: the /saul fallback must be the LAST entry. gcoap takes the first
 * matching entry, and this subtree entry matches every path below /saul. */
static const coap_resource_t _resources[] = {
    { "/cli/stats", COAP_GET | COAP_PUT, _stats_handler, NULL },
    { "/riot/board", COAP_GET, _riot_board_handler, NULL },
    { "/saul/accel", COAP_GET, _saul_accel_handler, NULL },
    { "/saul/btn", COAP_GET, _saul_btn_handler, NULL },
    { "/saul/gyro", COAP_GET, _saul_gyro_handler, NULL },
    { "/saul/hum", COAP_GET, _saul_hum_handler, NULL },
    { "/saul/led/blue", COAP_GET | COAP_PUT, _saul_led_blue_handler, NULL },
    { "/saul/led/red", COAP_GET | COAP_PUT, _saul_led_red_handler, NULL },
    { "/saul/led/rgb", COAP_GET | COAP_PUT, _saul_led_rgb_handler, NULL },
    { "/saul/light", COAP_GET, _saul_light_handler, NULL },
    { "/saul/mag", COAP_GET, _saul_mag_handler, NULL },
    { "/saul/press", COAP_GET, _saul_press_handler, NULL },
    { "/saul/prox", COAP_GET, _saul_prox_handler, NULL },
    { "/saul/temp", COAP_GET, _saul_temp_handler, NULL },
    { "/saul/voltage", COAP_GET, _saul_voltage_handler, NULL },
    { "/saul", COAP_GET | COAP_PUT | COAP_MATCH_SUBTREE, _saul_fallback_handler, NULL },
};

/* Extra link format params per resource (same index as _resources) */
static const char *_link_params[ARRAY_SIZE(_resources)] = {
    ";ct=0;rt=\"count\";obs",   /* /cli/stats */
};

static gcoap_listener_t _listener = {
    &_resources[0],
    ARRAY_SIZE(_resources),
    GCOAP_SOCKET_TYPE_UNDEF,
    _encode_link,
    NULL,
    NULL
};

/* Adds link format params to resource list */
static ssize_t _encode_link(const coap_resource_t *resource, char *buf,
                            size_t maxlen, coap_link_encoder_ctx_t *context) {
    ssize_t res = gcoap_encode_link(resource, buf, maxlen, context);
    if (res > 0) {
        if (_link_params[context->link_pos]
                && (strlen(_link_params[context->link_pos]) < (maxlen - res))) {
            if (buf) {
                memcpy(buf+res, _link_params[context->link_pos],
                       strlen(_link_params[context->link_pos]));
            }
            return res + strlen(_link_params[context->link_pos]);
        }
    }

    return res;
}

/*
 * Server callback for /cli/stats. Accepts either a GET or a PUT.
 *
 * GET: Returns the count of packets sent by the CLI.
 * PUT: Updates the count of packets. Rejects an obviously bad request, but
 *      allows any two byte value for example purposes. Semantically, the only
 *      valid action is to set the value to 0.
 */
static ssize_t _stats_handler(coap_pkt_t* pdu, uint8_t *buf, size_t len, coap_request_ctx_t *ctx)
{
    (void)ctx;

    /* read coap method type in packet */
    unsigned method_flag = coap_method2flag(coap_get_code_detail(pdu));

    switch (method_flag) {
        case COAP_GET:
            gcoap_resp_init(pdu, buf, len, COAP_CODE_CONTENT);
            coap_opt_add_format(pdu, COAP_FORMAT_TEXT);
            size_t resp_len = coap_opt_finish(pdu, COAP_OPT_FINISH_PAYLOAD);

            /* write the response buffer with the request count value */
            resp_len += fmt_u16_dec((char *)pdu->payload, req_count);
            return resp_len;

        case COAP_PUT:
            /* convert the payload to an integer and update the internal
               value */
            if (pdu->payload_len <= 5) {
                char payload[6] = { 0 };
                memcpy(payload, (char *)pdu->payload, pdu->payload_len);
                req_count = (uint16_t)strtoul(payload, NULL, 10);
                return gcoap_response(pdu, buf, len, COAP_CODE_CHANGED);
            }
            else {
                return gcoap_response(pdu, buf, len, COAP_CODE_BAD_REQUEST);
            }
    }

    return 0;
}

static ssize_t _riot_board_handler(coap_pkt_t *pdu, uint8_t *buf, size_t len,
                                   coap_request_ctx_t *ctx)
{
    (void)ctx;
    gcoap_resp_init(pdu, buf, len, COAP_CODE_CONTENT);
    coap_opt_add_format(pdu, COAP_FORMAT_TEXT);
    size_t resp_len = coap_opt_finish(pdu, COAP_OPT_FINISH_PAYLOAD);

    /* write the RIOT board name in the response buffer */
    if (pdu->payload_len >= strlen(RIOT_BOARD)) {
        memcpy(pdu->payload, RIOT_BOARD, strlen(RIOT_BOARD));
        return resp_len + strlen(RIOT_BOARD);
    }
    else {
        puts("gcoap_cli: msg buffer too small");
        return gcoap_response(pdu, buf, len, COAP_CODE_INTERNAL_SERVER_ERROR);
    }
}

void notify_observers(void)
{
    size_t len;
    uint8_t buf[CONFIG_GCOAP_PDU_BUF_SIZE];
    coap_pkt_t pdu;

    /* send Observe notification for /cli/stats */
    switch (gcoap_obs_init(&pdu, &buf[0], CONFIG_GCOAP_PDU_BUF_SIZE,
            &_resources[0])) {
    case GCOAP_OBS_INIT_OK:
        DEBUG("gcoap_cli: creating /cli/stats notification\n");
        coap_opt_add_format(&pdu, COAP_FORMAT_TEXT);
        len = coap_opt_finish(&pdu, COAP_OPT_FINISH_PAYLOAD);
        len += fmt_u16_dec((char *)pdu.payload, req_count);
        gcoap_obs_send(&buf[0], len, &_resources[0]);
        break;
    case GCOAP_OBS_INIT_UNUSED:
        DEBUG("gcoap_cli: no observer for /cli/stats\n");
        break;
    case GCOAP_OBS_INIT_ERR:
        DEBUG("gcoap_cli: error initializing /cli/stats notification\n");
        break;
    }
}

void server_init(void)
{
#if IS_USED(MODULE_GCOAP_DTLS)
    int res = credman_add(&credential);
    if (res < 0 && res != CREDMAN_EXIST) {
        /* ignore duplicate credentials */
        printf("gcoap: cannot add credential to system: %d\n", res);
        return;
    }
    sock_dtls_t *gcoap_sock_dtls = gcoap_get_sock_dtls();
    res = sock_dtls_add_credential(gcoap_sock_dtls, GCOAP_DTLS_CREDENTIAL_TAG);
    if (res < 0) {
        printf("gcoap: cannot add credential to DTLS sock: %d\n", res);
    }
#endif
    gcoap_register_listener(&_listener);
}
