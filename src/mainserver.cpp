#include "mainserver.h"
#include <WiFi.h>
#include <WebServer.h>
#include "global.h"
#include "logo_data.h"
#include "sensor_avg.h"   // LOGO_SRC: ảnh logo dạng data URI (tách ra khỏi mainserver.cpp cho gọn)

bool led1_state = false;
bool led2_state = false;
bool isAPMode = true;

WebServer server(80);

unsigned long connect_start_ms = 0;
// ---- Bài 4: máy trạng thái kết nối (AP luôn bật trong lúc kết nối) ----
//   IDLE --/connect--> CONNECTING --WL_CONNECTED--> CONNECTED --(đã giao IP | hết 30 s)--> chỉ còn STA
//                          |--hết 10 s--> FAILED (về AP-only, AP không hề tắt)
//   BOOT ở bất kỳ trạng thái nào -> startAP() -> IDLE
enum ConnState { CS_IDLE, CS_CONNECTING, CS_CONNECTED, CS_FAILED };
static ConnState connState = CS_IDLE;

static const unsigned long CONNECT_TIMEOUT_MS = 10000;  // quá 10 s -> thất bại
static const unsigned long AP_GRACE_MS        = 30000;  // tối đa giữ AP sau khi kết nối xong
static const unsigned long AP_OFF_DELAY_MS    = 3000;   // chờ sau khi trình duyệt đã nhận IP

static bool          pendingConnect = false;  // /connect đặt cờ, main_server_task thực hiện
static bool          ipDelivered    = false;  // trình duyệt đã đọc được kết quả "connected"
static unsigned long ipDelivered_ms = 0;
static unsigned long connected_ms   = 0;
static bool          staLinkUp      = false;  // theo dõi mất / có lại kết nối tới router
static String        failReason     = "";


String mainPage()
{
  // Chỉ hiển thị giá trị TRUNG BÌNH (tính trên ESP32), chưa có mẫu nào thì hiện "--"
  float temperature = 0, humidity = 0;
  bool hasAvg = getAverage(&temperature, &humidity);
  String tStr = hasAvg ? String(temperature, 1) : String("--");
  String hStr = hasAvg ? String(humidity, 1)    : String("--");
  String led1 = led1_state ? "ON" : "OFF";
  String led2 = led2_state ? "ON" : "OFF";

  String page;
  page.reserve(sizeof(LOGO_SRC) + 9000);

  page += R"rawliteral(
  <!DOCTYPE html>
  <html lang="vi">
  <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 Dashboard</title>
    <style>
      body {
        font-family: "Segoe UI", Arial, sans-serif;
        background: #f2f3f5;
        color: #333;
        text-align: center;
        margin: 0;
        height: 100vh;
        display: flex;
        flex-direction: column;
        align-items: center;
        justify-content: center;
      }

      .logo {
        width: 220px;
        height: 90px;
        border-radius: 20px;
        box-shadow: 0 4px 10px rgba(0,0,0,0.2);
        margin-bottom: 25px;
        background: #f2f3f5;
        object-fit: contain;
        padding: 10px 15px;
      }

      .container {
        background: linear-gradient(135deg, #1e90ff, #00bfff);
        padding: 35px 45px;
        border-radius: 20px;
        box-shadow: 0 4px 25px rgba(0,0,0,0.15);
        width: 90%;
        max-width: 400px;
        color: #fff;
        backdrop-filter: blur(6px);
      }

      h1 {
        font-size: 1.8em;
        margin-bottom: 20px;
      }

      .sensor {
        font-size: 1.1em;
        margin: 10px 0;
      }

      .sensor .val {
        font-weight: bold;
        color: #00ffcc;
        text-shadow: 0 0 3px rgba(0,0,0,0.35);
      }

      .sensor .tag {
        font-size: 0.85em;
        font-weight: bold;
        margin-left: 4px;
        text-shadow: 0 0 3px rgba(0,0,0,0.35);
      }

      button {
        margin: 10px;
        background: #00ffcc;
        color: #000;
        font-weight: bold;
        border: none;
        border-radius: 20px;
        padding: 10px 20px;
        cursor: pointer;
        transition: all 0.3s;
        font-size: 1em;
      }

      button:hover {
        background: #00e0b0;
        transform: scale(1.05);
      }

      #settings {
        background: #f2f3f5;
        color: #007bff;
        font-weight: bold;
      }

      #settings:hover {
        background: #e6f3ff;
      }
    </style>
  </head>

  <body>
    <img src=")rawliteral";
  page += LOGO_SRC;
  page += R"rawliteral(" alt="Project Icon" class="logo">
    <div class="container">
      <h1>📊 ESP32 Dashboard</h1>
      <div class="sensor">
        🌡️ Nhiệt độ)rawliteral";
  page += " (TB của " + String(AVG_N) + ")";
  page += R"rawliteral(: <span id="temp_icon" class="val"></span><span id="temp" class="val">)rawliteral";
  page += tStr;
  page += R"rawliteral(</span> &deg;C <span id="temp_lbl" class="tag"></span>
      </div>
      <div class="sensor">
        💧 Độ ẩm)rawliteral";
  page += " (TB của " + String(AVG_N) + ")";
  page += R"rawliteral(: <span id="hum_icon" class="val"></span><span id="hum" class="val">)rawliteral";
  page += hStr;
  page += R"rawliteral(</span> % <span id="hum_lbl" class="tag"></span>
      </div>

      <div>
        <button onclick='toggleLED(1)'>💡 LED1: <span id="l1">)rawliteral";
  page += led1;
  page += R"rawliteral(</span></button>
        <button onclick='toggleLED(2)'>💡 LED2: <span id="l2">)rawliteral";
  page += led2;
  page += R"rawliteral(</span></button>
      </div>

      <button id="settings" onclick="window.location='/settings'">⚙️ Cài đặt</button>
    </div>

    <script>
      function toggleLED(id) {
        fetch('/toggle?led='+id)
          .then(response=>response.json())
          .then(json=>{
            document.getElementById('l1').innerText=json.led1;
            document.getElementById('l2').innerText=json.led2;
          });
      }

      const POLL_MS = 3000;

      // Màu theo bảng ngưỡng; dùng chung cho nhiệt độ và độ ẩm
      const COLOR = { normal: '#00FFCC', caution: '#FFE066', warning: '#FF9F43', danger: '#FF4D4D' };
      const WARN_ICON = '⚠ ';

      // ---- Bài 2: ngưỡng nhiệt độ (°C), định nghĩa MỘT lần duy nhất ----
      const T_LIMIT = { caution: 30, warning: 35, danger: 40 };

      const T_STYLE = {
        normal:  { color: COLOR.normal,  icon: '',        label: 'Bình thường' },
        caution: { color: COLOR.caution, icon: '',        label: 'Chú ý' },
        warning: { color: COLOR.warning, icon: WARN_ICON, label: 'Cảnh báo' },
        danger:  { color: COLOR.danger,  icon: WARN_ICON, label: 'Nguy hiểm' }
      };

      // ---- Bài 3: mức độ ẩm do ESP32 tính (hum_level), trình duyệt chỉ hiển thị ----
      const H_STYLE = {
        ok:     { color: COLOR.normal,  icon: '',        label: 'Bình thường' },
        dry:    { color: COLOR.caution, icon: '',        label: 'Khô' },
        humid:  { color: COLOR.warning, icon: WARN_ICON, label: 'Ẩm' },
        danger: { color: COLOR.danger,  icon: WARN_ICON, label: 'Nguy hiểm' }
      };

      // Chọn mức nhiệt độ từ giá trị (so sánh từ mức cao xuống thấp)
      function tempLevel(t) {
        if (t >= T_LIMIT.danger)  return 'danger';
        if (t >= T_LIMIT.warning) return 'warning';
        if (t >= T_LIMIT.caution) return 'caution';
        return 'normal';
      }

      // Đặt màu giá trị, biểu tượng ⚠ phía trước và nhãn chữ phía sau
      function showLevel(id, st) {
        const icon = document.getElementById(id + '_icon');
        const val  = document.getElementById(id);
        const lbl  = document.getElementById(id + '_lbl');
        icon.innerText = st ? st.icon  : '';
        icon.style.color = st ? st.color : '';
        val.style.color  = st ? st.color : '';
        lbl.innerText  = st ? st.label : '';
        lbl.style.color  = st ? st.color : '';
      }

      function updateSensors() {
        fetch('/sensors')
          .then(res=>res.json())
          .then(d=>{
            if (d.temp === null || d.hum === null) {      // chưa có mẫu nào
              document.getElementById('temp').innerText = '--';
              document.getElementById('hum').innerText  = '--';
              showLevel('temp', null);
              showLevel('hum', null);
              return;
            }
            document.getElementById('temp').innerText = d.temp.toFixed(1);
            showLevel('temp', T_STYLE[tempLevel(d.temp)]);
            document.getElementById('hum').innerText = d.hum.toFixed(1);
            showLevel('hum', H_STYLE[d.hum_level] || H_STYLE.ok);
          })
          .catch(()=>{});
      }

      updateSensors();
      setInterval(updateSensors, POLL_MS);
    </script>
  </body>
  </html>
  )rawliteral";
  return page;
}

String settingsPage()
{
  String page;
  page.reserve(sizeof(LOGO_SRC) + 6000);

  page += R"rawliteral(
  <!DOCTYPE html>
  <html lang="vi">
  <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Wi-Fi Settings</title>
    <style>
      body {
        font-family: "Segoe UI", Arial, sans-serif;
        background: #f2f3f5;
        color: #333;
        text-align: center;
        margin: 0;
        height: 100vh;
        display: flex;
        flex-direction: column;
        align-items: center;
        justify-content: center;
      }

      .logo {
        width: 220px;
        height: 90px;
        border-radius: 20px;
        box-shadow: 0 4px 10px rgba(0,0,0,0.2);
        margin-bottom: 25px;
        background: #f2f3f5;
        object-fit: contain;
        padding: 10px 15px;
      }

      .container {
        background: linear-gradient(135deg, #1e90ff, #00bfff);
        padding: 35px 45px;
        border-radius: 20px;
        box-shadow: 0 4px 25px rgba(0,0,0,0.15);
        width: 90%;
        max-width: 400px;
        color: #f2f3f5;
        backdrop-filter: blur(6px);
      }

      h1 {
        font-size: 1.8em;
        margin-bottom: 20px;
      }

      input[type=text], input[type=password] {
        width: 100%;
        padding: 10px;
        border: none;
        border-radius: 10px;
        font-size: 1em;
        box-sizing: border-box;
        margin-bottom: 15px;
        outline: none;
      }

      button {
        margin-top: 10px;
        background: #00ffcc;
        color: #000;
        font-weight: bold;
        border: none;
        border-radius: 25px;
        padding: 10px 20px;
        cursor: pointer;
        transition: all 0.3s;
        font-size: 1em;
      }

      button:hover {
        background: #00e0b0;
        transform: scale(1.05);
      }

      button:disabled {
        opacity: 0.6;
        cursor: not-allowed;
        transform: none;
      }

      #back {
        background: #f2f3f5;
        color: #007bff;
        margin-left: 5px;
      }

      #back:hover {
        background: #e6f3ff;
      }

      #msg {
        margin-top: 10px;
        font-weight: 500;
      }
    </style>
  </head>

  <body>
    <img src=")rawliteral";
  page += LOGO_SRC;
  page += R"rawliteral(" alt="Project Icon" class="logo">
    <div class="container">
      <h1>⚙️ Cấu hình Wi-Fi</h1>
      <form id="wifiForm">
        <input name="ssid" id="ssid" type="text" placeholder="Tên Wi-Fi (SSID)" required><br>
        <input name="password" id="pass" type="password" placeholder="Mật khẩu (bỏ trống nếu không có)"><br><br>
        <button type="submit" id="connectBtn">Kết nối</button>
        <button type="button" id="back" onclick="window.location='/'">Quay lại</button>
      </form>
      <div id="msg"></div>
    </div>

    <script>
      const POLL_MS = 1000;          // hỏi /status mỗi 1 s
      const REQ_TIMEOUT_MS = 2500;   // mỗi yêu cầu chờ tối đa 2,5 s
      const LOST_HINT_AFTER = 15;    // sau ngần ấy lần hỏi liền nhau thất bại thì đưa ra gợi ý

      const msg = document.getElementById('msg');
      const btn = document.getElementById('connectBtn');
      let timer = null, failCount = 0, startedAt = 0;

      function stopPolling() {
        if (timer) { clearInterval(timer); timer = null; }
        btn.disabled = false;
      }

      function pollStatus() {
        const ctrl = new AbortController();
        const to = setTimeout(() => ctrl.abort(), REQ_TIMEOUT_MS);
        fetch('/status', { signal: ctrl.signal })
          .then(r => r.json())
          .then(s => {
            clearTimeout(to);
            failCount = 0;
            if (s.state === 'connecting') {
              msg.innerText = '⏳ Đang kết nối... ' + Math.round((Date.now() - startedAt) / 1000) + ' s';
            } else if (s.state === 'connected') {
              stopPolling();
              msg.innerHTML = '✅ Đã kết nối! IP mới: <b>' + s.ip + '</b><br>' +
                'AP sẽ tắt sau vài giây. Hãy nối điện thoại vào cùng Wi-Fi rồi mở ' +
                '<a href="http://' + s.ip + '" style="color:#fff">http://' + s.ip + '</a>';
            } else if (s.state === 'failed') {
              stopPolling();
              msg.innerText = '❌ Kết nối thất bại (' + s.reason + '). Kiểm tra SSID / mật khẩu (mạng 2,4 GHz) rồi thử lại.';
            } else {
              stopPolling();
              msg.innerText = '';
            }
          })
          .catch(() => {
            clearTimeout(to);
            failCount++;
            if (failCount >= LOST_HINT_AFTER) {
              msg.innerText = '⚠️ Mất liên lạc với ESP32. Nếu mạng ESP32 đã biến mất thì kết nối có thể đã thành công ' +
                '(router khác kênh Wi-Fi): hãy xem IP trên Serial Monitor hoặc nối lại vào AP của ESP32.';
            } else {
              msg.innerText = '⏳ Đang kết nối... (mất liên lạc tạm thời, đang thử lại)';
            }
          });
      }

      document.getElementById('wifiForm').onsubmit = function(e){
        e.preventDefault();
        let ssid = document.getElementById('ssid').value;
        let pass = document.getElementById('pass').value;
        btn.disabled = true;
        msg.innerText = 'Đang gửi yêu cầu...';
        fetch('/connect?ssid='+encodeURIComponent(ssid)+'&pass='+encodeURIComponent(pass))
          .then(r => r.text().then(t => ({ ok: r.ok, text: t })))
          .then(res => {
            if (!res.ok) { btn.disabled = false; msg.innerText = res.text; return; }
            startedAt = Date.now();
            failCount = 0;
            msg.innerText = '⏳ ' + res.text;
            if (timer) clearInterval(timer);
            timer = setInterval(pollStatus, POLL_MS);
          })
          .catch(() => { btn.disabled = false; msg.innerText = 'Không gửi được yêu cầu tới ESP32'; });
      };
    </script>
  </body>
  </html>
  )rawliteral";
  return page;
}

// ========== Handlers ==========
void handleRoot() { server.send(200, "text/html", mainPage()); }

void handleToggle()
{
  int led = server.arg("led").toInt();
  if (led == 1)
  {
    led1_state = !led1_state;
    digitalWrite(LED1_PIN, led1_state ? HIGH : LOW);   // B6: điều khiển LED1 thật
  }
  else if (led == 2)
  {
    led2_state = !led2_state;
    digitalWrite(LED2_PIN, led2_state ? HIGH : LOW);   // B6: điều khiển LED2 thật
  }
  server.send(200, "application/json",
              "{\"led1\":\"" + String(led1_state ? "ON" : "OFF") +
                  "\",\"led2\":\"" + String(led2_state ? "ON" : "OFF") + "\"}");
}

void handleSensors()
{
  // Chỉ trả về giá trị TRUNG BÌNH; chưa có mẫu nào -> null
  float t, h;
  String json;
  if (getAverage(&t, &h))
  {
    json = "{\"temp\":" + String(t, 2) + ",\"hum\":" + String(h, 2);
    json += ",\"hum_level\":\"" + String(glob_hum_level) + "\"";   // mức do ESP32 tính
    json += "}";
  }
  else
  {
    json = "{\"temp\":null,\"hum\":null}";
  }
  server.send(200, "application/json", json);
}

void handleSettings() { server.send(200, "text/html", settingsPage()); }

void handleConnect()
{
  String s = server.arg("ssid");
  if (s.length() == 0)
  {
    server.send(400, "text/plain", "SSID không được để trống");
    return;
  }
  wifi_ssid = s;
  wifi_password = server.arg("pass");

  // 1) Trả lời trình duyệt TRƯỚC khi đụng tới chế độ Wi-Fi
  server.send(200, "text/plain", "Connecting....");

  // 2) Chỉ đặt cờ; main_server_task sẽ bắt đầu kết nối (AP vẫn giữ nguyên)
  failReason = "";
  ipDelivered = false;
  connState = CS_CONNECTING;
  pendingConnect = true;
}

// Trang cài đặt hỏi route này mỗi giây để biết kết quả kết nối
void handleStatus()
{
  const char *st = "idle";
  switch (connState)
  {
    case CS_CONNECTING: st = "connecting"; break;
    case CS_CONNECTED:  st = "connected";  break;
    case CS_FAILED:     st = "failed";     break;
    default: break;
  }
  String json = String("{\"state\":\"") + st + "\",\"ip\":\"";
  if (connState == CS_CONNECTED) json += WiFi.localIP().toString();
  json += "\",\"reason\":\"" + failReason + "\"}";
  server.send(200, "application/json", json);

  if (connState == CS_CONNECTED && !ipDelivered)    // trình duyệt đã nhận được IP mới
  {
    ipDelivered = true;
    ipDelivered_ms = millis();
  }
}

// ========== WiFi ==========
void setupServer()
{
  server.on("/", HTTP_GET, handleRoot);
  server.on("/toggle", HTTP_GET, handleToggle);
  server.on("/sensors", HTTP_GET, handleSensors);
  server.on("/settings", HTTP_GET, handleSettings);
  server.on("/connect", HTTP_GET, handleConnect);
  server.on("/status", HTTP_GET, handleStatus);
  server.begin();
}

void startAP()
{
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(ssid.c_str(), password.c_str()))
    Serial.println("softAP failed (password >= 8?)");    // FIX
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());                       // 192.168.4.1
  isAPMode = true;
  connState = CS_IDLE;
  pendingConnect = false;
  staLinkUp = false;
  isWifiConnected = false;                               // FIX
}

void connectToWiFi()
{
  WiFi.mode(WIFI_AP_STA);                 // AP vẫn chạy, chỉ thêm giao diện STA
  if (!isAPMode)                          // đang ở chế độ STA-only: bật lại AP
  {
    WiFi.softAP(ssid.c_str(), password.c_str());
    isAPMode = true;
  }
  if (wifi_password.isEmpty())
    WiFi.begin(wifi_ssid.c_str());        // mạng mở (không mật khẩu)
  else
    WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
  Serial.print("Connecting to: ");
  Serial.println(wifi_ssid);              // FIX: không in mật khẩu, có xuống dòng
}

// ========== Main task ==========
void main_server_task(void *pvParameters)
{
  pinMode(BOOT_PIN, INPUT_PULLUP);
  pinMode(LED1_PIN, OUTPUT);                     // FIX: thêm vào
  pinMode(LED2_PIN, OUTPUT);                     // FIX: thêm vào

  startAP();
  setupServer();                                 // FIX: chỉ một lần

  while (1)
  {
    server.handleClient();                       // phục vụ các yêu cầu đang chờ

    // Nút BOOT -> quay về chế độ AP (hủy cả lần kết nối đang dở / đã xong)
    if (digitalRead(BOOT_PIN) == LOW)
    {
      vTaskDelay(pdMS_TO_TICKS(100));            // chống dội (debounce)
      if (digitalRead(BOOT_PIN) == LOW && (!isAPMode || connState != CS_IDLE))
        startAP();
    }

    // /connect vừa yêu cầu: bắt đầu kết nối (đổi chế độ Wi-Fi chỉ làm ở đây)
    if (pendingConnect)
    {
      pendingConnect = false;
      isWifiConnected = false;                   // dừng việc gửi dữ liệu cũ (nếu có)
      connect_start_ms = millis();
      connectToWiFi();
    }

    if (connState == CS_CONNECTING)
    {
      if (WiFi.status() == WL_CONNECTED)
      {
        Serial.print("STA IP address: ");
        Serial.println(WiFi.localIP());
        connState = CS_CONNECTED;
        connected_ms = millis();
        staLinkUp = true;
        isWifiConnected = true;                  // Internet access
        xSemaphoreGive(xBinarySemaphoreInternet);   // báo hiệu: Internet sẵn sàng
        // AP chưa tắt: chờ trình duyệt đọc IP mới qua /status (xem phần CS_CONNECTED)
      }
      else if (millis() - connect_start_ms > CONNECT_TIMEOUT_MS)
      {
        wl_status_t ws = WiFi.status();
        if (ws == WL_NO_SSID_AVAIL)      failReason = "không tìm thấy SSID";
        else if (ws == WL_CONNECT_FAILED) failReason = "có thể sai mật khẩu";
        else                              failReason = "hết thời gian chờ";
        Serial.println("WiFi connect failed! Back to AP.");
        WiFi.disconnect();
        WiFi.mode(WIFI_AP);                      // bỏ STA, KHÔNG đụng tới AP
        Serial.print("AP IP address: ");
        Serial.println(WiFi.softAPIP());
        isAPMode = true;
        isWifiConnected = false;
        connState = CS_FAILED;                   // trang cài đặt sẽ đọc được lý do
      }
    }
    else if (connState == CS_CONNECTED)
    {
      // Tắt AP an toàn: khi trình duyệt đã nhận IP (+3 s) hoặc sau 30 s, rồi chỉ còn STA
      if (isAPMode && ((ipDelivered && millis() - ipDelivered_ms > AP_OFF_DELAY_MS) ||
                       (millis() - connected_ms > AP_GRACE_MS)))
      {
        WiFi.mode(WIFI_STA);
        isAPMode = false;
        Serial.println("AP off -> STA only");
      }

      // Theo dõi mất / có lại kết nối tới router
      bool up = (WiFi.status() == WL_CONNECTED);
      if (up != staLinkUp)
      {
        staLinkUp = up;
        isWifiConnected = up;
        if (up)
        {
          Serial.print("STA reconnected, IP: ");
          Serial.println(WiFi.localIP());
          xSemaphoreGive(xBinarySemaphoreInternet);
        }
        else
        {
          Serial.println("STA link lost");
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));               // nhường CPU
  }
}
