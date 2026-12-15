/* 哥哥一号机 V0.2 Halloween
 * 离线颜文字表情 + 眨眼 + 看向两边 + 搓搓害羞反应
 * 新增全屏万圣节贺卡，并加入离线自动循环
 */

#include "Display_ST7789.h"
// #include "Audio_PCM5101.h"   // V0.1 暂时不用音频
#include "RTC_PCF85063.h"
#include "Gyro_QMI8658.h"
#include "LVGL_Driver.h"
#include "PWR_Key.h"
#include "SD_Card.h"
// #include "LVGL_Example.h"    // 示例程序已停用
#include "BAT_Driver.h"
#include "Wireless.h"


// ============================================================
// 原有驱动任务
// ============================================================

void DriverTask(void *parameter)
{
  Wireless_Test2();

  while (1) {
    PWR_Loop();
    BAT_Get_Volts();
    PCF85063_Loop();
    QMI8658_Loop();

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void Driver_Loop()
{
  xTaskCreatePinnedToCore(
    DriverTask,
    "DriverTask",
    4096,
    NULL,
    3,
    NULL,
    0
  );
}


// ============================================================
// 表情类型
// ============================================================

enum GPT_FaceState {
  GPT_FACE_NORMAL,
  GPT_FACE_HAPPY,
  GPT_FACE_SHY,
  GPT_FACE_SAD,
  GPT_FACE_HALLOWEEN
};
// ============================================================
// 网页远程表情控制
// -1 = 自动循环
//  0 = 默认
//  1 = 开心
//  2 = 害羞
//  3 = 伤心
//  4 = 万圣节（全屏 HAPPY HALLOWEEN! 贺卡）
// ============================================================

static int gptRemoteFace = -1;

void GPT_SetRemoteFace(int face)
{
  gptRemoteFace = face;
}


// ============================================================
// 表情对象
// ============================================================

static lv_obj_t *gptFaceRoot = NULL;

// 默认脸 ・ω・
static lv_obj_t *normalLeftEye = NULL;
static lv_obj_t *normalRightEye = NULL;
static lv_obj_t *normalLeftBlink = NULL;
static lv_obj_t *normalRightBlink = NULL;
static lv_obj_t *normalMouth = NULL;
static lv_obj_t *normalLeftCheek = NULL;
static lv_obj_t *normalRightCheek = NULL;

// 开心脸 ≧▽≦
static lv_obj_t *happyLeftEye = NULL;
static lv_obj_t *happyRightEye = NULL;
static lv_obj_t *happyMouth = NULL;
static lv_obj_t *happyLeftCheek = NULL;
static lv_obj_t *happyRightCheek = NULL;

// 害羞脸 ////▽////
static lv_obj_t *shyLeftEye = NULL;
static lv_obj_t *shyRightEye = NULL;
static lv_obj_t *shyMouth = NULL;
static lv_obj_t *shyBlush[6];

// 伤心脸 ╥﹏╥
static lv_obj_t *sadLeftEye = NULL;
static lv_obj_t *sadRightEye = NULL;
static lv_obj_t *sadLeftTear = NULL;
static lv_obj_t *sadRightTear = NULL;
static lv_obj_t *sadMouth = NULL;

// 万圣节全屏贺卡
static lv_obj_t *halloweenCard = NULL;
static lv_obj_t *halloweenHappyLabel = NULL;
static lv_obj_t *halloweenTitleLabel = NULL;


// ============================================================
// 线条坐标
// ============================================================

// 默认 ω 嘴巴
static lv_point_t normalMouthPoints[] = {
  {132, 154},
  {142, 166},
  {152, 154},
  {160, 166},
  {168, 154},
  {178, 166},
  {188, 154}
};

// 开心眼睛：≧ ≦
static lv_point_t happyLeftEyePoints[] = {
  {92, 76},
  {112, 94},
  {92, 112}
};

static lv_point_t happyRightEyePoints[] = {
  {228, 76},
  {208, 94},
  {228, 112}
};

// 开心嘴巴：▽
static lv_point_t happyMouthPoints[] = {
  {132, 145},
  {160, 174},
  {188, 145}
};

// 害羞眼睛
static lv_point_t shyLeftEyePoints[] = {
  {92, 96},
  {116, 96}
};

static lv_point_t shyRightEyePoints[] = {
  {204, 96},
  {228, 96}
};

// 害羞嘴巴：▽
static lv_point_t shyMouthPoints[] = {
  {140, 145},
  {160, 165},
  {180, 145}
};

// 伤心眼睛
static lv_point_t sadLeftEyePoints[] = {
  {92, 94},
  {114, 88}
};

static lv_point_t sadRightEyePoints[] = {
  {206, 88},
  {228, 94}
};

// 伤心嘴巴：﹏
static lv_point_t sadMouthPoints[] = {
  {132, 166},
  {142, 157},
  {152, 166},
  {160, 157},
  {168, 166},
  {178, 157},
  {188, 166}
};


// ============================================================
// 创建图形的小工具
// ============================================================

static lv_obj_t *GPT_MakePart(
  lv_obj_t *parent,
  int x,
  int y,
  int w,
  int h,
  uint32_t color
)
{
  lv_obj_t *part = lv_obj_create(parent);

  lv_obj_set_pos(part, x, y);
  lv_obj_set_size(part, w, h);

  lv_obj_set_style_bg_color(part, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(part, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(part, 0, 0);
  lv_obj_set_style_radius(part, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_pad_all(part, 0, 0);

  lv_obj_clear_flag(part, LV_OBJ_FLAG_SCROLLABLE);

  return part;
}

static lv_obj_t *GPT_MakeLine(
  lv_obj_t *parent,
  lv_point_t *points,
  uint16_t pointCount,
  uint32_t color,
  int width
)
{
  lv_obj_t *line = lv_line_create(parent);

  lv_line_set_points(line, points, pointCount);
  lv_obj_set_style_line_color(line, lv_color_hex(color), 0);
  lv_obj_set_style_line_width(line, width, 0);
  lv_obj_set_style_line_rounded(line, true, 0);

  return line;
}

// 5x7 粗体像素字：不依赖额外字体库，在所有现有工程配置中都能稳定显示
static void GPT_GetBlockGlyph(char c, uint8_t rows[7])
{
  for (int i = 0; i < 7; i++) rows[i] = 0;

  switch (c) {
    case 'A': { uint8_t r[7] = {14,17,17,31,17,17,17}; memcpy(rows,r,7); break; }
    case 'E': { uint8_t r[7] = {31,16,16,30,16,16,31}; memcpy(rows,r,7); break; }
    case 'H': { uint8_t r[7] = {17,17,17,31,17,17,17}; memcpy(rows,r,7); break; }
    case 'L': { uint8_t r[7] = {16,16,16,16,16,16,31}; memcpy(rows,r,7); break; }
    case 'N': { uint8_t r[7] = {17,25,25,21,19,19,17}; memcpy(rows,r,7); break; }
    case 'O': { uint8_t r[7] = {14,17,17,17,17,17,14}; memcpy(rows,r,7); break; }
    case 'P': { uint8_t r[7] = {30,17,17,30,16,16,16}; memcpy(rows,r,7); break; }
    case 'W': { uint8_t r[7] = {17,17,17,21,21,21,10}; memcpy(rows,r,7); break; }
    case 'Y': { uint8_t r[7] = {17,17,10,4,4,4,4}; memcpy(rows,r,7); break; }
    case '!': { uint8_t r[7] = {4,4,4,4,4,0,4}; memcpy(rows,r,7); break; }
  }
}

static void GPT_DrawBlockText(
  lv_obj_t *parent,
  const char *text,
  int y,
  int scale,
  uint32_t color
)
{
  int count = 0;
  while (text[count] != '\0') count++;

  int textWidth = (count * 6 - 1) * scale;
  int startX = (320 - textWidth) / 2;

  for (int letter = 0; letter < count; letter++) {
    uint8_t rows[7];
    GPT_GetBlockGlyph(text[letter], rows);

    for (int row = 0; row < 7; row++) {
      int col = 0;
      while (col < 5) {
        if ((rows[row] & (1 << (4 - col))) == 0) {
          col++;
          continue;
        }

        int runStart = col;
        while (col < 5 && (rows[row] & (1 << (4 - col)))) col++;

        GPT_MakePart(
          parent,
          startX + (letter * 6 + runStart) * scale,
          y + row * scale,
          (col - runStart) * scale,
          scale,
          color
        );
      }
    }
  }
}

static void GPT_SetHidden(lv_obj_t *object, bool hidden)
{
  if (object == NULL) {
    return;
  }

  if (hidden) {
    lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
  }
}


// ============================================================
// 隐藏全部表情
// ============================================================

static void GPT_HideAllFaces()
{
  GPT_SetHidden(normalLeftEye, true);
  GPT_SetHidden(normalRightEye, true);
  GPT_SetHidden(normalLeftBlink, true);
  GPT_SetHidden(normalRightBlink, true);
  GPT_SetHidden(normalMouth, true);
  GPT_SetHidden(normalLeftCheek, true);
  GPT_SetHidden(normalRightCheek, true);

  GPT_SetHidden(happyLeftEye, true);
  GPT_SetHidden(happyRightEye, true);
  GPT_SetHidden(happyMouth, true);
  GPT_SetHidden(happyLeftCheek, true);
  GPT_SetHidden(happyRightCheek, true);

  GPT_SetHidden(shyLeftEye, true);
  GPT_SetHidden(shyRightEye, true);
  GPT_SetHidden(shyMouth, true);

  for (int i = 0; i < 6; i++) {
    GPT_SetHidden(shyBlush[i], true);
  }

  GPT_SetHidden(sadLeftEye, true);
  GPT_SetHidden(sadRightEye, true);
  GPT_SetHidden(sadLeftTear, true);
  GPT_SetHidden(sadRightTear, true);
  GPT_SetHidden(sadMouth, true);

  GPT_SetHidden(halloweenCard, true);
}


// ============================================================
// 绘制当前表情
// ============================================================

static void GPT_DrawFace(
  int face,
  bool blinking,
  int gazeOffset,
  int sway
)
{
  GPT_HideAllFaces();

  // 搓搓时整张脸一起左右摆动
  lv_obj_set_x(gptFaceRoot, sway);

  if (face == GPT_FACE_NORMAL) {

    if (blinking) {
      GPT_SetHidden(normalLeftBlink, false);
      GPT_SetHidden(normalRightBlink, false);
    } else {
      GPT_SetHidden(normalLeftEye, false);
      GPT_SetHidden(normalRightEye, false);

      lv_obj_set_x(normalLeftEye, 100 + gazeOffset);
      lv_obj_set_x(normalRightEye, 200 + gazeOffset);
    }

    GPT_SetHidden(normalMouth, false);
    GPT_SetHidden(normalLeftCheek, false);
    GPT_SetHidden(normalRightCheek, false);
  }

  else if (face == GPT_FACE_HAPPY) {
    GPT_SetHidden(happyLeftEye, false);
    GPT_SetHidden(happyRightEye, false);
    GPT_SetHidden(happyMouth, false);
    GPT_SetHidden(happyLeftCheek, false);
    GPT_SetHidden(happyRightCheek, false);
  }

  else if (face == GPT_FACE_SHY) {
    GPT_SetHidden(shyLeftEye, false);
    GPT_SetHidden(shyRightEye, false);
    GPT_SetHidden(shyMouth, false);

    for (int i = 0; i < 6; i++) {
      GPT_SetHidden(shyBlush[i], false);
    }
  }

  else if (face == GPT_FACE_SAD) {
    GPT_SetHidden(sadLeftEye, false);
    GPT_SetHidden(sadRightEye, false);
    GPT_SetHidden(sadLeftTear, false);
    GPT_SetHidden(sadRightTear, false);
    GPT_SetHidden(sadMouth, false);
  }

  else if (face == GPT_FACE_HALLOWEEN) {
    // 独立贺卡页：不显示五官，只显示大字和小南瓜
    GPT_SetHidden(halloweenCard, false);
  }
}


// ============================================================
// 创建全部表情
// ============================================================

void GPT_Face_Create()
{
  lv_obj_t *screen = lv_scr_act();

  lv_obj_clean(screen);

  lv_obj_set_style_bg_color(screen, lv_color_hex(0x05080F), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

  gptFaceRoot = lv_obj_create(screen);

  lv_obj_set_pos(gptFaceRoot, 0, 0);
  lv_obj_set_size(gptFaceRoot, 320, 240);
  lv_obj_set_style_bg_opa(gptFaceRoot, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(gptFaceRoot, 0, 0);
  lv_obj_set_style_pad_all(gptFaceRoot, 0, 0);

  lv_obj_clear_flag(gptFaceRoot, LV_OBJ_FLAG_SCROLLABLE);

  const uint32_t CYAN = 0x80E9FF;
  const uint32_t PINK = 0xFF8FB7;

  // ----------------------------------------------------------
  // 默认脸 ・ω・
  // ----------------------------------------------------------

  normalLeftEye =
    GPT_MakePart(gptFaceRoot, 100, 78, 22, 34, CYAN);

  normalRightEye =
    GPT_MakePart(gptFaceRoot, 200, 78, 22, 34, CYAN);

  normalLeftBlink =
    GPT_MakePart(gptFaceRoot, 96, 94, 30, 7, CYAN);

  normalRightBlink =
    GPT_MakePart(gptFaceRoot, 196, 94, 30, 7, CYAN);

  normalMouth =
    GPT_MakeLine(
      gptFaceRoot,
      normalMouthPoints,
      7,
      CYAN,
      8
    );

  normalLeftCheek =
    GPT_MakePart(gptFaceRoot, 76, 145, 20, 8, PINK);

  normalRightCheek =
    GPT_MakePart(gptFaceRoot, 224, 145, 20, 8, PINK);


  // ----------------------------------------------------------
  // 开心脸 ≧▽≦
  // ----------------------------------------------------------

  happyLeftEye =
    GPT_MakeLine(
      gptFaceRoot,
      happyLeftEyePoints,
      3,
      CYAN,
      9
    );

  happyRightEye =
    GPT_MakeLine(
      gptFaceRoot,
      happyRightEyePoints,
      3,
      CYAN,
      9
    );

  happyMouth =
    GPT_MakeLine(
      gptFaceRoot,
      happyMouthPoints,
      3,
      CYAN,
      9
    );

  happyLeftCheek =
    GPT_MakePart(gptFaceRoot, 70, 143, 28, 11, PINK);

  happyRightCheek =
    GPT_MakePart(gptFaceRoot, 222, 143, 28, 11, PINK);


  // ----------------------------------------------------------
  // 害羞脸 ////▽////
  // ----------------------------------------------------------

  shyLeftEye =
    GPT_MakeLine(
      gptFaceRoot,
      shyLeftEyePoints,
      2,
      CYAN,
      8
    );

  shyRightEye =
    GPT_MakeLine(
      gptFaceRoot,
      shyRightEyePoints,
      2,
      CYAN,
      8
    );

  shyMouth =
    GPT_MakeLine(
      gptFaceRoot,
      shyMouthPoints,
      3,
      CYAN,
      8
    );

  shyBlush[0] =
    GPT_MakePart(gptFaceRoot, 64, 137, 7, 20, PINK);

  shyBlush[1] =
    GPT_MakePart(gptFaceRoot, 76, 133, 7, 20, PINK);

  shyBlush[2] =
    GPT_MakePart(gptFaceRoot, 88, 137, 7, 20, PINK);

  shyBlush[3] =
    GPT_MakePart(gptFaceRoot, 225, 137, 7, 20, PINK);

  shyBlush[4] =
    GPT_MakePart(gptFaceRoot, 237, 133, 7, 20, PINK);

  shyBlush[5] =
    GPT_MakePart(gptFaceRoot, 249, 137, 7, 20, PINK);


  // ----------------------------------------------------------
  // 伤心脸 ╥﹏╥
  // ----------------------------------------------------------

  sadLeftEye =
    GPT_MakeLine(
      gptFaceRoot,
      sadLeftEyePoints,
      2,
      CYAN,
      8
    );

  sadRightEye =
    GPT_MakeLine(
      gptFaceRoot,
      sadRightEyePoints,
      2,
      CYAN,
      8
    );

  sadLeftTear =
    GPT_MakePart(gptFaceRoot, 100, 103, 11, 39, CYAN);

  sadRightTear =
    GPT_MakePart(gptFaceRoot, 209, 103, 11, 39, CYAN);

  sadMouth =
    GPT_MakeLine(
      gptFaceRoot,
      sadMouthPoints,
      7,
      CYAN,
      8
    );


  // ----------------------------------------------------------
  // 万圣节全屏贺卡：两行大字 + 图形小南瓜
  // ----------------------------------------------------------

  halloweenCard = lv_obj_create(gptFaceRoot);
  lv_obj_set_pos(halloweenCard, 0, 0);
  lv_obj_set_size(halloweenCard, 320, 240);
  lv_obj_set_style_bg_opa(halloweenCard, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(halloweenCard, 0, 0);
  lv_obj_set_style_pad_all(halloweenCard, 0, 0);
  lv_obj_clear_flag(halloweenCard, LV_OBJ_FLAG_SCROLLABLE);

  // 保留两个对象指针以兼容原有隐藏逻辑；文字本身改由粗体像素图形绘制
  halloweenHappyLabel = lv_label_create(halloweenCard);
  lv_label_set_text(halloweenHappyLabel, "");
  halloweenTitleLabel = lv_label_create(halloweenCard);
  lv_label_set_text(halloweenTitleLabel, "");

  // HAPPY 使用 5 倍像素，HALLOWEEN! 使用 4 倍像素：更大、更粗、更醒目
  GPT_DrawBlockText(halloweenCard, "HAPPY", 35, 5, 0xFFB000);
  GPT_DrawBlockText(halloweenCard, "HALLOWEEN!", 84, 4, 0xFF9F1C);

  // 不使用 emoji 字体，直接用 LVGL 图形拼一个稳定显示的小南瓜
  lv_obj_t *pumpkinLeft = GPT_MakePart(halloweenCard, 121, 151, 45, 49, 0xFF7A00);
  lv_obj_t *pumpkinMiddle = GPT_MakePart(halloweenCard, 139, 145, 42, 59, 0xFF9F1C);
  lv_obj_t *pumpkinRight = GPT_MakePart(halloweenCard, 158, 151, 45, 49, 0xFF7A00);
  lv_obj_t *pumpkinStem = GPT_MakePart(halloweenCard, 155, 135, 10, 17, 0x55B84A);
  lv_obj_set_style_radius(pumpkinStem, 3, 0);

  // 保证中间瓜瓣和瓜蒂位于正确层级
  lv_obj_move_foreground(pumpkinMiddle);
  lv_obj_move_foreground(pumpkinStem);

  GPT_DrawFace(GPT_FACE_NORMAL, false, 0, 0);
}


// ============================================================
// 搓搓检测
// ============================================================

static bool gptTouchDown = false;
static bool gptRubbed = false;

static int gptLastX = 0;
static int gptLastY = 0;
static int gptMoveSum = 0;

static unsigned long gptMoveWindow = 0;
static unsigned long gptLastRub = 0;


// 由 LVGL_Driver.cpp 调用
extern bool NotesTouch(bool pressed);
void GPT_TouchUpdate(bool pressed, int x, int y)
{
  if(NotesTouch(pressed))return;
  unsigned long now = millis();

  if (!pressed) {
    gptTouchDown = false;
    gptRubbed = false;
    gptMoveSum = 0;
    return;
  }

  if (!gptTouchDown) {
    gptTouchDown = true;
    gptRubbed = false;

    gptLastX = x;
    gptLastY = y;

    gptMoveSum = 0;
    gptMoveWindow = now;
    return;
  }

  if (now - gptMoveWindow > 350) {
    gptMoveSum = 0;
    gptMoveWindow = now;
  }

  int movement =
    abs(x - gptLastX) + abs(y - gptLastY);

  gptLastX = x;
  gptLastY = y;

  // 忽略触摸屏很小的坐标抖动
  if (movement >= 3) {
    gptMoveSum += movement;
  }

  // 移动距离达到条件，判定为搓搓
  if (gptMoveSum >= 18) {
    gptRubbed = true;
    gptLastRub = now;

    gptMoveSum = 0;
    gptMoveWindow = now;
  }
}


// ============================================================
// Arduino 初始化
// ============================================================

void setup()
{
  Serial.setRxBufferSize(1024);
  Serial.begin(115200);
  Flash_test();
  PWR_Init();
  BAT_Init();
  I2C_Init();
  PCF85063_Init();
  QMI8658_Init();
  Backlight_Init();

  SD_Init();

  // Audio_Init();      // V0.1 暂时不用音频

  LCD_Init();
  Lvgl_Init();

  GPT_Face_Create();
  GPT_NetworkBegin();

  randomSeed(micros());

  // Driver_Loop();     // V0.1 暂时不启动网络任务
}


// ============================================================
// 主循环
// ============================================================

void loop()
{
  Lvgl_Loop();
  GPT_NetworkLoop();

  unsigned long now = millis();

  // 眨眼
  static bool eyesClosed = false;
  static unsigned long blinkTimer = 0;
  static unsigned long nextBlink = 3000;

  // 看向两边
  static int gazeState = 0;
  static unsigned long gazeTimer = 0;

  // 离线表情循环
  static GPT_FaceState offlineFace = GPT_FACE_NORMAL;
  static unsigned long offlineTimer = 0;
  // 0=开心、1=伤心、2=万圣节贺卡
  static uint8_t nextSpecialFace = 0;

  // 搓搓状态
  static bool wasRubbing = false;
  static unsigned long rubStart = 0;

  // 控制绘制速度
  static unsigned long drawTimer = 0;


  bool rubbing =
    gptTouchDown &&
    gptRubbed &&
    (now - gptLastRub < 450);


  // 刚刚开始搓
  if (rubbing && !wasRubbing) {
    rubStart = now;
  }


  // 搓完以后重新计算离线表情时间
  if (!rubbing && wasRubbing) {
    eyesClosed = false;
    gazeState = 0;
    offlineFace = GPT_FACE_NORMAL;

    blinkTimer = now;
    gazeTimer = now;
    offlineTimer = now;

    nextBlink = random(2000, 5001);
  }

  wasRubbing = rubbing;


  // ----------------------------------------------------------
  // 没有搓搓时，运行离线表情
  // ----------------------------------------------------------

  if (!rubbing) {

    if (offlineFace == GPT_FACE_NORMAL) {

      // 随机眨眼
      if (!eyesClosed && now - blinkTimer >= nextBlink) {
        eyesClosed = true;
        blinkTimer = now;
      }
      else if (eyesClosed && now - blinkTimer >= 180) {
        eyesClosed = false;
        blinkTimer = now;
        nextBlink = random(2000, 5001);
      }

      // 左看、回中、右看、回中
      if (!eyesClosed && now - gazeTimer >= 2500) {
        gazeState = (gazeState + 1) % 4;
        gazeTimer = now;
      }

      // 普通脸持续约 8 秒
      if (now - offlineTimer >= 8000) {
        eyesClosed = false;
        gazeState = 0;

        if (nextSpecialFace == 0) {
          offlineFace = GPT_FACE_HAPPY;
        }
        else if (nextSpecialFace == 1) {
          offlineFace = GPT_FACE_SAD;
        }
        else {
          offlineFace = GPT_FACE_HALLOWEEN;
        }

        nextSpecialFace = (nextSpecialFace + 1) % 3;
        offlineTimer = now;
      }
    }

    else {
      // 开心/伤心持续约 2 秒；万圣节贺卡持续约 3 秒
      unsigned long specialDuration =
        (offlineFace == GPT_FACE_HALLOWEEN) ? 3000 : 2000;

      if (now - offlineTimer >= specialDuration) {
        offlineFace = GPT_FACE_NORMAL;

        eyesClosed = false;
        gazeState = 0;

        blinkTimer = now;
        gazeTimer = now;
        offlineTimer = now;

        nextBlink = random(2000, 5001);
      }
    }
  }


  // ----------------------------------------------------------
  // 每隔约 20 毫秒刷新一次脸
  // ----------------------------------------------------------

  if (now - drawTimer >= 20) {
    drawTimer = now;

    GPT_FaceState faceToDraw = offlineFace;
    int gazeOffset = 0;
    int sway = 0;

    if (rubbing) {
      faceToDraw = GPT_FACE_SHY;

      // 搓搓时整张脸轻轻左右摇
      int phase = (now - rubStart) % 600;

      if (phase < 300) {
        sway = -8 + phase * 16 / 300;
      } else {
        sway = 8 - (phase - 300) * 16 / 300;
      }
    }
    else if (gptRemoteFace >= 0 && gptRemoteFace <= 4) {
      faceToDraw = (GPT_FaceState)gptRemoteFace;
      eyesClosed = false;
      gazeOffset = 0;
    }
    else if (offlineFace == GPT_FACE_NORMAL) {
      if (gazeState == 1) {
        gazeOffset = -12;
      }

      if (gazeState == 3) {
        gazeOffset = 12;
      }
    }

    GPT_DrawFace(
      faceToDraw,
      eyesClosed && offlineFace == GPT_FACE_NORMAL,
      gazeOffset,
      sway
    );
  }

  vTaskDelay(pdMS_TO_TICKS(5));
}
