/**
 * @file    speed.c
 * @brief   Speed + wheel rpm from a trimpot. See speed.h.
 */
#include "speed.h"

#define PI_F            3.14159265f
#define INCH_TO_M       0.0254f
#define ADC_TIMEOUT_MS  10U

static ADC_HandleTypeDef *s_adc = NULL;

static float    s_adcFilt  = 0.0f;   /* low-pass filtered ADC value */
static uint8_t  s_first    = 1U;
static uint16_t s_speedX10 = 0U;
static uint16_t s_rpm      = 0U;

/* One ADC conversion (polling). Returns 0..4095, or -1 on error. */
static int32_t adc_read_once(void)
{
  uint32_t v;

  if (HAL_ADC_Start(s_adc) != HAL_OK) { return -1; }
  if (HAL_ADC_PollForConversion(s_adc, ADC_TIMEOUT_MS) != HAL_OK)
  {
    (void)HAL_ADC_Stop(s_adc);
    return -1;
  }
  v = HAL_ADC_GetValue(s_adc);
  (void)HAL_ADC_Stop(s_adc);
  return (int32_t)v;
}

void Speed_Init(ADC_HandleTypeDef *hadc)
{
  s_adc      = hadc;
  s_first    = 1U;
  s_speedX10 = 0U;
  s_rpm      = 0U;
}

uint8_t Speed_Update(void)
{
  uint32_t sum = 0U, n = 0U, i;
  int32_t  v;
  float    avg, a, kmh, d_m, rpm;

  if (s_adc == NULL) { return 0U; }

  /* 1) average several readings (removes ADC noise) */
  for (i = 0U; i < SPEED_SAMPLES; i++)
  {
    v = adc_read_once();
    if (v >= 0) { sum += (uint32_t)v; n++; }
  }
  if (n == 0U) { return 0U; }
  avg = (float)sum / (float)n;

  /* 2) smooth it (stops the needle from jittering) */
  if (s_first != 0U) { s_adcFilt = avg; s_first = 0U; }
  else               { s_adcFilt += 0.2f * (avg - s_adcFilt); }

  /* 3) ADC -> speed, with a dead zone at both ends */
  a = s_adcFilt;
  if      (a <= (float)SPEED_ADC_MIN) { kmh = 0.0f; }
  else if (a >= (float)SPEED_ADC_MAX) { kmh = SPEED_MAX_KMH; }
  else
  {
    kmh = (a - (float)SPEED_ADC_MIN) * SPEED_MAX_KMH
          / (float)(SPEED_ADC_MAX - SPEED_ADC_MIN);
  }

  /* 4) speed -> wheel rpm:  rpm = (kmh*1000/60) / (pi * D[m]) */
  d_m = WHEEL_DIAMETER_IN * INCH_TO_M;
  rpm = (kmh * 1000.0f / 60.0f) / (PI_F * d_m);

  s_speedX10 = (uint16_t)(kmh * 10.0f + 0.5f);
  s_rpm      = (uint16_t)(rpm + 0.5f);
  return 1U;
}

uint16_t Speed_GetAdc(void)    { return (uint16_t)(s_adcFilt + 0.5f); }
uint16_t Speed_GetKmhX10(void) { return s_speedX10; }
uint16_t Speed_GetRpm(void)    { return s_rpm; }
