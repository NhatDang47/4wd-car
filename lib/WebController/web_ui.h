#ifndef WEB_UI_H
#define WEB_UI_H

const char *html_head =
    "<!DOCTYPE html><html><head><meta name='viewport' "
    "content='width=device-width, initial-scale=1, user-scalable=no'>"
    "<style>"
    "body{background:#222;color:#fff;font-family:sans-serif;text-align:center;"
    "touch-action:none;}"
    ".btn{width:80px;height:80px;background:#444;border-radius:10px;margin:"
    "10px;font-size:24px;border:none;color:#fff;user-select:none;}"
    ".btn:active{background:#00ff00;}"
    ".nav-btn{padding:10px 20px;border-radius:5px;border:none;color:white;font-weight:bold;margin:10px;cursor:pointer;}"
    ".input-field{padding:10px;margin:5px;border-radius:5px;border:1px solid #555;background:#333;color:white;width:200px;box-sizing:border-box;}"
    "</style></head><body>"
    "<h2>ESP32 ROVER CONTROL</h2>"
    "<p>Status: <span id='status' style='color:red;'>Disconnected</span></p>";

const char *html_sta = 
    "<button class='nav-btn' style='background:#d9534f;' "
    "onclick=\"if(confirm('Disconnect and switch to AP mode?')) fetch('/disconnect', {method:'POST'}).then(()=>setTimeout(()=>location.reload(), 2000))\">"
    "Disconnect WiFi</button>";

const char *html_ap = 
    "<div style='background:#333;padding:15px;margin:10px auto;max-width:300px;border-radius:10px;'>"
    "<h3>Setup WiFi</h3>"
    "<form action='/wifi' method='POST' onsubmit='setTimeout(()=>location.reload(), 3000)'>"
    "<input type='text' name='ssid' class='input-field' placeholder='WiFi SSID' required><br>"
    "<input type='password' name='pass' class='input-field' placeholder='Password (Empty if none)'><br>"
    "<button type='submit' class='nav-btn' style='background:#5cb85c;'>Save & Connect</button>"
    "</form></div>";

const char *html_controls =
    "<div><button class='btn' id='W'>W</button></div>"
    "<div>"
    "<button class='btn' id='A'>A</button>"
    "<button class='btn' id='S'>S</button>"
    "<button class='btn' id='D'>D</button>"
    "</div>";

const char *html_script =
    "<script>"
    "let ws = new WebSocket('ws://' + location.hostname + '/ws');"
    "let currentCmd = '0';"
    "let timer = null;"
    "ws.onopen = () => { document.getElementById('status').innerText = 'Connected'; document.getElementById('status').style.color = 'green'; };"
    "ws.onclose = () => { document.getElementById('status').innerText = 'Disconnected'; document.getElementById('status').style.color = 'red'; };"
    "function send(cmd) {"
    "  if(ws.readyState === WebSocket.OPEN) ws.send(cmd);"
    "}"
    "function startAction(cmd) {"
    "  if(currentCmd !== cmd) {"
    "    currentCmd = cmd;"
    "    send(cmd);"
    "    if(timer) clearInterval(timer);"
    "    timer = setInterval(() => { send(cmd); }, 200);"
    "  }"
    "}"
    "function stopAction() {"
    "  currentCmd = '0';"
    "  send('0');"
    "  if(timer) clearInterval(timer);"
    "  timer = null;"
    "}"
    "document.addEventListener('keydown', e => { let k = e.key.toUpperCase(); if(['W','A','S','D'].includes(k)) startAction(k); });"
    "document.addEventListener('keyup', e => { if(['W','A','S','D'].includes(e.key.toUpperCase())) stopAction(); });"
    "['W','A','S','D'].forEach(id => {"
    "  let b = document.getElementById(id);"
    "  b.addEventListener('touchstart', e => { e.preventDefault(); startAction(id); });"
    "  b.addEventListener('touchend', e => { e.preventDefault(); stopAction(); });"
    "  b.addEventListener('mousedown', e => { startAction(id); });"
    "  b.addEventListener('mouseup', e => { stopAction(); });"
    "});"
    "</script></body></html>";

#endif