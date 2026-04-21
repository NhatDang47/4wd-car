#include "web_controller.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "web_ui.h"

volatile char current_command = '0';
volatile uint32_t last_command_time = 0;

static esp_err_t html_get_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, html_page, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t ws_handler(httpd_req_t *req) {
  if (req->method == HTTP_GET) {
    ESP_LOGI("WS", "Handshake done, the new connection was opened");
    return ESP_OK;
  }

  httpd_ws_frame_t ws_pkt;
  uint8_t *buf = NULL;
  memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
  ws_pkt.type = HTTPD_WS_TYPE_TEXT;

  /* Step 1: Call function with zero length to get the actual length (len) of the
   * payload */
  esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
  if (ret != ESP_OK) {
    ESP_LOGE("WS", "httpd_ws_recv_frame failed to get frame len with %d", ret);
    return ret;
  }

  /* Step 2: If there is data, allocate or use a large enough buffer to hold it */
  if (ws_pkt.len > 0) {
    // Limit to avoid buffer overflow attacks
    if (ws_pkt.len > 128) {
      ESP_LOGW("WS", "Frame too large: %d bytes", (int)ws_pkt.len);
      return ESP_FAIL;
    }

    buf = calloc(1, ws_pkt.len + 1);
    if (buf == NULL) {
      ESP_LOGE("WS", "Failed to calloc memory for data");
      return ESP_ERR_NO_MEM;
    }

    ws_pkt.payload = buf;
    /* Step 3: Actually receive with the prepared buffer */
    ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
    if (ret != ESP_OK) {
      ESP_LOGE("WS", "httpd_ws_recv_frame failed with %d", ret);
      free(buf);
      return ret;
    }

    // Update control command
    current_command = ws_pkt.payload[0];
    last_command_time = (uint32_t)(esp_timer_get_time() / 1000);

    // Debug: Log the received command
    // ESP_LOGI("WS", "Got packet: %s", (char*)ws_pkt.payload);

    free(buf);
  }
  return ESP_OK;
}

void web_controller_init(void) {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  httpd_handle_t server = NULL;

  if (httpd_start(&server, &config) == ESP_OK) {
    httpd_uri_t uri_get = {.uri = "/",
                           .method = HTTP_GET,
                           .handler = html_get_handler,
                           .user_ctx = NULL};
    httpd_uri_t uri_ws = {.uri = "/ws",
                          .method = HTTP_GET,
                          .handler = ws_handler,
                          .user_ctx = NULL,
                          .is_websocket = true};

    httpd_register_uri_handler(server, &uri_get);
    httpd_register_uri_handler(server, &uri_ws);
  }
}