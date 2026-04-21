#include "web_controller.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "web_ui.h"
#include "wifi_manager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <ctype.h>

volatile char current_command = '0';
volatile uint32_t last_command_time = 0;

static esp_err_t html_get_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  httpd_resp_send_chunk(req, html_head, HTTPD_RESP_USE_STRLEN);
  
  if (wifi_is_ap_mode()) {
      httpd_resp_send_chunk(req, html_ap, HTTPD_RESP_USE_STRLEN);
  } else {
      httpd_resp_send_chunk(req, html_sta, HTTPD_RESP_USE_STRLEN);
  }
  
  httpd_resp_send_chunk(req, html_controls, HTTPD_RESP_USE_STRLEN);
  httpd_resp_send_chunk(req, html_script, HTTPD_RESP_USE_STRLEN);
  httpd_resp_send_chunk(req, NULL, 0); // End chunked response
  return ESP_OK;
}

static void url_decode(char *dst, const char *src) {
    char a, b;
    while (*src) {
        if ((*src == '%') && ((a = src[1]) && (b = src[2])) && (isxdigit((unsigned char)a) && isxdigit((unsigned char)b))) {
            if (a >= 'a') a -= 'a' - 'A';
            else if (a >= 'A') a -= ('A' - 10);
            else a -= '0';
            
            if (b >= 'a') b -= 'a' - 'A';
            else if (b >= 'A') b -= ('A' - 10);
            else b -= '0';
            
            *dst++ = 16 * a + b;
            src += 3;
        } else if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

static esp_err_t wifi_post_handler(httpd_req_t *req) {
    char buf[128];
    int ret, remaining = req->content_len;

    if (remaining >= sizeof(buf)) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    if ((ret = httpd_req_recv(req, buf, remaining)) <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    buf[ret] = '\0';
    
    char ssid_enc[64] = {0};
    char pass_enc[128] = {0};
    char ssid[32] = {0};
    char pass[64] = {0};
    
    if (httpd_query_key_value(buf, "ssid", ssid_enc, sizeof(ssid_enc)) == ESP_OK) {
        httpd_query_key_value(buf, "pass", pass_enc, sizeof(pass_enc)); // pass might be empty
        url_decode(ssid, ssid_enc);
        url_decode(pass, pass_enc);
        
        httpd_resp_set_type(req, "text/html");
        httpd_resp_send(req, "WiFi Saved. Rebooting...", HTTPD_RESP_USE_STRLEN);
        
        vTaskDelay(pdMS_TO_TICKS(500));
        wifi_save_and_restart(ssid, pass);
    } else {
        httpd_resp_send_500(req);
    }
    return ESP_OK;
}

static esp_err_t disconnect_post_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, "WiFi Cleared. Rebooting to AP mode...", HTTPD_RESP_USE_STRLEN);
    
    vTaskDelay(pdMS_TO_TICKS(500));
    wifi_clear_and_restart();
    return ESP_OK;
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

  esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
  if (ret != ESP_OK) {
    ESP_LOGE("WS", "httpd_ws_recv_frame failed to get frame len with %d", ret);
    return ret;
  }

  if (ws_pkt.len > 0) {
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
    ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
    if (ret != ESP_OK) {
      ESP_LOGE("WS", "httpd_ws_recv_frame failed with %d", ret);
      free(buf);
      return ret;
    }

    current_command = ws_pkt.payload[0];
    last_command_time = (uint32_t)(esp_timer_get_time() / 1000);

    free(buf);
  }
  return ESP_OK;
}

void web_controller_init(void) {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  // Increase max URI handlers because we added /wifi and /disconnect
  config.max_uri_handlers = 10;
  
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
    httpd_uri_t uri_wifi = {.uri = "/wifi",
                           .method = HTTP_POST,
                           .handler = wifi_post_handler,
                           .user_ctx = NULL};
    httpd_uri_t uri_disconnect = {.uri = "/disconnect",
                           .method = HTTP_POST,
                           .handler = disconnect_post_handler,
                           .user_ctx = NULL};

    httpd_register_uri_handler(server, &uri_get);
    httpd_register_uri_handler(server, &uri_ws);
    httpd_register_uri_handler(server, &uri_wifi);
    httpd_register_uri_handler(server, &uri_disconnect);
  }
}