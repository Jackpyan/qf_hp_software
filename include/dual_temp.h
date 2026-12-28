#ifndef _DUAL_TEMP_H_
#define _DUAL_TEMP_H_

#include <Arduino.h>

#define DUAL_TEMP_NUM 2
#define DUAL_TEMP_DEFAULT_1 100
#define DUAL_TEMP_DEFAULT_2 150
#define DUAL_TEMP_EEPROM_ADD 3200
#define DUAL_TEMP_RECORD_SIZE 9

typedef struct
{
    int16_t temp[DUAL_TEMP_NUM]; // 两档恒温预设温度
    uint8_t slot;                // 当前激活槽 0/1
} dual_temp_data_t;

extern dual_temp_data_t dual_temp_data;

int16_t dual_temp_clamp(int16_t temp);
uint8_t dual_temp_get_active();
int16_t dual_temp_get(uint8_t slot);
void dual_temp_set(uint8_t slot, int16_t temp);
void dual_temp_switch();           // 切换激活槽（先同步当前值再换槽）
void dual_temp_set_factory_defaults(); // 恢复出厂默认 T1=100 T2=150
void dual_temp_init_from_user();   // 无有效记录时：T1沿用当前设定、T2=150
bool dual_temp_clamp_all();        // 最高温变化后同步限幅两槽，返回是否有改动
void dual_temp_build_record(uint8_t *buf);
bool dual_temp_parse_record(const uint8_t *buf);

#endif
