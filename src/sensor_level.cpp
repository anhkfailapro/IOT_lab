#include "sensor_level.h"

static const char *const HUM_NAMES[]  = {"dry", "ok", "humid", "danger"};
static const float       HUM_THR[]    = {H_DRY, H_HUMID, H_DANGER};
static const char *const TEMP_NAMES[] = {"normal", "caution", "warning", "danger"};
static const float       TEMP_THR[]   = {T_CAUTION, T_WARNING, T_DANGER};

static int classify(float v, const float *thr, int nthr)
{
  int lvl = 0;
  while (lvl < nthr && v >= thr[lvl]) lvl++;
  return lvl;
}

static int stepLevel(int cur, float v, const float *thr, int nthr, float hyst)
{
  while (cur < nthr && v >= thr[cur]) cur++;
  while (cur > 0 && v < thr[cur - 1] - hyst) cur--;
  return cur;
}

const char *humLevel(float h)
{
  static int cur = -1;  
  int next;
  if (cur < 0)
  {
    next = classify(h, HUM_THR, 3);
    Serial.printf("[HUM] level init: %s (%.1f %%)\n", HUM_NAMES[next], h);
  }
  else
  {
    next = stepLevel(cur, h, HUM_THR, 3, H_HYST);
    if (next != cur)
      Serial.printf("[HUM] level %s -> %s (%.1f %%)\n", HUM_NAMES[cur], HUM_NAMES[next], h);
  }
  cur = next;
  return HUM_NAMES[cur];
}

const char *tempLevel(float t)
{
  static int cur = -1;
  int next;
  if (cur < 0)
  {
    next = classify(t, TEMP_THR, 3);
    Serial.printf("[TEMP] level init: %s (%.1f C)\n", TEMP_NAMES[next], t);
  }
  else
  {
    next = stepLevel(cur, t, TEMP_THR, 3, T_HYST);
    if (next != cur)
      Serial.printf("[TEMP] level %s -> %s (%.1f C)\n", TEMP_NAMES[cur], TEMP_NAMES[next], t);
  }
  cur = next;
  return TEMP_NAMES[cur];
}
