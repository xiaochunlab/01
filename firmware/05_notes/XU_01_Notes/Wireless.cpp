#include "Wireless.h"
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>


bool WIFI_Connection = false;
uint8_t WIFI_NUM = 0;
uint8_t BLE_NUM = 0;
bool Scan_finish = false;


// 主程序里的表情遥控接口
extern void GPT_SetRemoteFace(int face);


// ============================================================
// GPT-01 热点与网页服务器
// ============================================================

static WebServer GPT_Server(80);

#include <WiFiClientSecure.h>
#include "secrets.h"
#include "lvgl.h"
#include <time.h>

struct NoteFrame {
  uint32_t version, seconds;
  uint8_t face, height, reserved[2];
  uint8_t pixels[9600];
};
static_assert(sizeof(NoteFrame)==9612);
static NoteFrame incoming, pending;
static uint8_t pixels[9608] __attribute__((aligned(4)));
static lv_img_dsc_t image;
static lv_obj_t *note=nullptr;
static uint32_t shownAt, lifetime, active;
static volatile uint32_t dismissed=0;
static QueueHandle_t frames;
static bool suppressTouch=false, held=false;
static void closeNote(){
  if(!active) return;
  dismissed=active;
  active=0;
  lv_obj_add_flag(note,LV_OBJ_FLAG_HIDDEN);
}
bool NotesTouch(bool pressed){
  if(!pressed){held=false;suppressTouch=false;return false;}
  if(!held && active){closeNote();suppressTouch=true;}
  held=true;
  return suppressTouch;
}
static void worker(void*){
  uint32_t last=0;
  for(;;){
    vTaskDelay(pdMS_TO_TICKS(1500));
    if(WiFi.status()!=WL_CONNECTED || time(nullptr)<1700000000) continue;
    WiFiClientSecure tls;
    tls.setCACert(ROOT_CA);
    HTTPClient http;
    http.setTimeout(4500);
    http.setConnectTimeout(4500);
    if(!http.begin(tls,NOTE_URL)) continue;
    http.addHeader("Authorization",String("Bearer ")+DEVICE_TOKEN);
    http.addHeader("X-Note-Version",String(last));
    uint32_t ack=dismissed;
    if(ack) http.addHeader("X-Note-Dismissed",String(ack));
    int status=http.GET(), n=http.getSize();
    if(status==200 && (n==12 || n==2572 || n==9612)){
      auto stream=http.getStreamPtr();
      stream->setTimeout(4500);
      if(stream->readBytes((uint8_t*)&incoming,n)==(size_t)n &&
         incoming.version && incoming.version!=last && incoming.face<=5 &&
         incoming.seconds<=3600 && n==12+40*incoming.height){
        last=incoming.version;
        xQueueOverwrite(frames,&incoming);
      }
    }
    http.end();
  }
}
static void GPT_CloudLoop(){
  static bool started=false;
  if(!started && WiFi.status()==WL_CONNECTED){
    if(!frames)frames=xQueueCreate(1,sizeof(NoteFrame));
    if(!frames)return;
    configTime(0,0,"pool.ntp.org","time.cloudflare.com");
    started=xTaskCreate(worker,"notes",12288,nullptr,1,nullptr)==pdPASS;
  }
  if(active && lifetime && (uint32_t)(millis()-shownAt)>=lifetime) closeNote();
  if(!frames || !xQueueReceive(frames,&pending,0)) return;
  GPT_SetRemoteFace((int)pending.face-1);
  if(note) lv_obj_add_flag(note,LV_OBJ_FLAG_HIDDEN);
  active=0;
  if(!pending.height)return;
  if(!note)note=lv_img_create(lv_layer_top());
  lv_img_cache_invalidate_src(&image);
  image.header.cf=LV_IMG_CF_INDEXED_1BIT;
  image.header.w=320;image.header.h=pending.height;
  image.data=pixels;image.data_size=8+40*pending.height;
  lv_img_buf_set_palette(&image,0,lv_color_hex(0x112233));
  lv_img_buf_set_palette(&image,1,lv_color_hex(0x71c4ff));
  memcpy(pixels+8,pending.pixels,40*pending.height);
  lv_img_set_src(note,&image);
  lv_obj_align(note,LV_ALIGN_BOTTOM_MID,0,0);
  lv_obj_clear_flag(note,LV_OBJ_FLAG_HIDDEN);
  lv_obj_invalidate(note);
  shownAt=millis();lifetime=1000UL*pending.seconds;active=pending.version;
}
static const char *GPT_AP_NAME="GPT-01";

static const char GPT_HOME_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">

<head>
  <meta charset="UTF-8">

  <meta name="viewport"
        content="width=device-width, initial-scale=1.0">

  <title>GPT-01</title>

  <style>
    * {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      padding: 24px;
      background: #05080f;
      color: #80e9ff;
      font-family: Arial, "Microsoft YaHei", sans-serif;
    }

    .card {
      width: 100%;
      max-width: 350px;
      padding: 30px 22px;
      border: 2px solid #80e9ff;
      border-radius: 24px;
      text-align: center;
      box-shadow: 0 0 28px rgba(128, 233, 255, 0.25);
    }

    .face {
      font-size: 48px;
      margin-bottom: 14px;
    }

    h1 {
      margin: 0 0 8px;
      font-size: 27px;
    }

    .lab {
      margin: 8px 0 24px;
      color: #ff8fb7;
    }

    .buttons {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 12px;
    }

    .button {
      display: block;
      padding: 14px 8px;
      border: 1px solid #80e9ff;
      border-radius: 14px;
      color: #80e9ff;
      background: rgba(128, 233, 255, 0.08);
      text-decoration: none;
      font-size: 17px;
      font-weight: bold;
    }

    .button:active {
      color: #05080f;
      background: #80e9ff;
    }

    .auto {
      grid-column: 1 / 3;
      color: #ff8fb7;
      border-color: #ff8fb7;
      background: rgba(255, 143, 183, 0.08);
    }

    .small {
      margin-top: 22px;
      color: #8d99a6;
      font-size: 13px;
    }
  </style>
</head>

<body>
  <div class="card">

    <div class="face">・ω・</div>

    <h1>GPT-01 ONLINE</h1>

    <div class="lab">
      XIAOCHUN LAB
    </div>

    <div class="buttons">

      <a class="button auto"
         href="/face?value=-1">
        自动循环
      </a>

      <a class="button"
         href="/face?value=0">
        默认
      </a>

      <a class="button"
         href="/face?value=1">
        开心
      </a>

      <a class="button"
         href="/face?value=2">
        害羞
      </a>

      <a class="button"
         href="/face?value=3">
        伤心
      </a>

    </div>

    <div class="small">
      Prototype 001 · Local Face Control
    </div>

  </div>
</body>
</html>
)rawliteral";


// ============================================================
// 网页请求处理
// ============================================================

static void GPT_HandleHomePage()
{
  GPT_Server.send_P(
    200,
    "text/html; charset=utf-8",
    GPT_HOME_PAGE
  );
}


static void GPT_HandleFaceCommand()
{
  if (!GPT_Server.hasArg("value")) {
    GPT_Server.send(
      400,
      "text/plain; charset=utf-8",
      "缺少表情参数"
    );

    return;
  }

  int face = GPT_Server.arg("value").toInt();

  if (face < -1 || face > 4) {
    GPT_Server.send(
      400,
      "text/plain; charset=utf-8",
      "表情参数错误"
    );

    return;
  }

  GPT_SetRemoteFace(face);

  // 完成以后自动回到控制页面
  GPT_Server.sendHeader("Location", "/");

  GPT_Server.send(
    303,
    "text/plain",
    ""
  );
}


// ============================================================
// 启动网络
// ============================================================

void GPT_NetworkBegin()
{
  printf("\r\n");
  printf("Trying home WiFi...\r\n");

  // 第一选择：连接家里的 Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  WiFi.begin(
    HOME_WIFI_NAME,
    HOME_WIFI_PASSWORD
  );

  unsigned long connectStart = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - connectStart < 12000
  ) {
    delay(250);
    printf(".");
  }

  // 成功连接家里的 Wi-Fi
  if (WiFi.status() == WL_CONNECTED) {

    WIFI_Connection = true;

    printf("\r\n");
    printf("Home WiFi connected\r\n");
    printf(
      "IP address: %s\r\n",
      WiFi.localIP().toString().c_str()
    );

    // 给哥哥一号机一个好记的网址
    if (MDNS.begin("gpt-01")) {
      MDNS.addService("http", "tcp", 80);

      printf(
        "Open: http://gpt-01.local\r\n"
      );
    }
  }

  // 家里 Wi-Fi 连接失败，自动恢复 GPT-01 热点
  else {

    printf("\r\n");
    printf("Home WiFi unavailable\r\n");
    printf("Starting GPT-01 hotspot...\r\n");

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    delay(150);

    WiFi.mode(WIFI_AP);

    WIFI_Connection = WiFi.softAP(
      GPT_AP_NAME,
      GPT_AP_PASSWORD
    );

    if (WIFI_Connection) {
      printf("GPT-01 hotspot started\r\n");
      printf("Open: http://192.168.4.1\r\n");
    }
    else {
      printf("GPT-01 hotspot failed\r\n");
    }
  }

  // 网页主页
  GPT_Server.on(
    "/",
    HTTP_GET,
    GPT_HandleHomePage
  );

  // 表情控制接口
  GPT_Server.on(
    "/face",
    HTTP_GET,
    GPT_HandleFaceCommand
  );

  GPT_Server.begin();

  printf("GPT-01 web server started\r\n");
}
void GPT_NetworkLoop()
{
  GPT_Server.handleClient();
  GPT_CloudLoop();
}


// ============================================================
// 保留厂家旧接口，避免主程序报错
// ============================================================

int wifi_scan_number()
{
  return 0;
}


int ble_scan_number()
{
  return 0;
}


void Wireless_Test2()
{
  // V0.2 不再运行厂家扫描测试
}
