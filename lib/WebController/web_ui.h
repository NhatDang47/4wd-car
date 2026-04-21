#ifndef WEB_UI_H
#define WEB_UI_H

// Minimalist Web UI: Capture keydown/keyup and touchstart/touchend events.
// BUFFER PROTECTION: Only send command when key state CHANGES, do not send
// continuously when held down.
const char *html_page =
    "<!DOCTYPE html><html><head><meta name='viewport' "
    "content='width=device-width, initial-scale=1, user-scalable=no'>"
    "<style>"
    "body{background:#222;color:#fff;font-family:sans-serif;text-align:center;"
    "touch-action:none;}"
    ".btn{width:80px;height:80px;background:#444;border-radius:10px;margin:"
    "10px;font-size:24px;border:none;color:#fff;user-select:none;}"
    ".btn:active{background:#00ff00;}"
    "</style></head><body>"
    "<h2>ESP32 ROVER CONTROL</h2>"
    "<p>Status: <span id='status' style='color:red;'>Disconnected</span></p>"
    "<div><button class='btn' id='W'>W</button></div>"
    "<div>"
    "<button class='btn' id='A'>A</button>"
    "<button class='btn' id='S'>S</button>"
    "<button class='btn' id='D'>D</button>"
    "</div>"
    "<script>"
    "let ws = new WebSocket('ws://' + location.hostname + '/ws');"
    "let currentCmd = '0';"
    "let timer = null;"

    "ws.onopen = () => { document.getElementById('status').innerText = "
    "'Connected'; document.getElementById('status').style.color = 'green'; };"
    "ws.onclose = () => { document.getElementById('status').innerText = "
    "'Disconnected'; document.getElementById('status').style.color = 'red'; };"

    "function send(cmd) {"
    "  if(ws.readyState === WebSocket.OPEN) ws.send(cmd);"
    "}"

    "function startAction(cmd) {"
    "  if(currentCmd !== cmd) {"
    "    currentCmd = cmd;"
    "    send(cmd);" // Send the first packet immediately
    "    if(timer) clearInterval(timer);"
    "    timer = setInterval(() => { send(cmd); }, 200);" // Repeat sending every
                                                          // 200ms (Heartbeat)
    "  }"
    "}"

    "function stopAction() {"
    "  currentCmd = '0';"
    "  send('0');"
    "  if(timer) clearInterval(timer);"
    "  timer = null;"
    "}"

    "document.addEventListener('keydown', e => { let k = e.key.toUpperCase(); "
    "if(['W','A','S','D'].includes(k)) startAction(k); });"
    "document.addEventListener('keyup', e => { "
    "if(['W','A','S','D'].includes(e.key.toUpperCase())) stopAction(); });"

    "['W','A','S','D'].forEach(id => {"
    "  let b = document.getElementById(id);"
    "  b.addEventListener('touchstart', e => { e.preventDefault(); "
    "startAction(id); });"
    "  b.addEventListener('touchend', e => { e.preventDefault(); stopAction(); "
    "});"
    "  b.addEventListener('mousedown', e => { startAction(id); });"
    "  b.addEventListener('mouseup', e => { stopAction(); });"
    "});"
    "</script></body></html>";

#endif