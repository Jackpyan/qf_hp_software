#include "dual_temp.h"
#include "user_datas.h"

dual_temp_data_t dual_temp_data = {{DUAL_TEMP_DEFAULT_1, DUAL_TEMP_DEFAULT_2}, 0};

static const uint8_t dual_temp_magic0 = 0xA5;
static const uint8_t dual_temp_magic1 = 0x5A;
static const uint8_t dual_temp_ver = 1;

int16_t dual_temp_clamp(int16_t temp)
{
    int16_t max_temp = user_datas.adc_hotbed_max_temp;
    if (max_temp < 40)
        max_temp = 40;
    if (temp < 40)
        temp = 40;
    else if (temp > max_temp)
        temp = max_temp;
    return temp;
}

uint8_t dual_temp_get_active()
{
    return dual_temp_data.slot & 0x01;
}

int16_t dual_temp_get(uint8_t slot)
{
    if (slot >= DUAL_TEMP_NUM)
        slot = 0;
    if (slot == dual_temp_get_active())
        return user_datas.pwm_temp_buf;
    return dual_temp_data.temp[slot];
}

void dual_temp_set(uint8_t slot, int16_t temp)
{
    if (slot >= DUAL_TEMP_NUM)
        return;
    temp = dual_temp_clamp(temp);
    dual_temp_data.temp[slot] = temp;
    if (slot == dual_temp_get_active())
        user_datas.pwm_temp_buf = temp;
}

void dual_temp_switch()
{
    uint8_t old_slot = dual_temp_get_active();
    dual_temp_data.temp[old_slot] = dual_temp_clamp(user_datas.pwm_temp_buf);
    dual_temp_data.slot = old_slot ^ 0x01;
    user_datas.pwm_temp_buf = dual_temp_clamp(dual_temp_data.temp[dual_temp_data.slot]);
}

void dual_temp_set_factory_defaults()
{
    dual_temp_data.slot = 0;
    dual_temp_data.temp[0] = dual_temp_clamp(DUAL_TEMP_DEFAULT_1);
    dual_temp_data.temp[1] = dual_temp_clamp(DUAL_TEMP_DEFAULT_2);
    user_datas.pwm_temp_buf = dual_temp_data.temp[0];
}

void dual_temp_init_from_user()
{
    dual_temp_data.slot = 0;
    dual_temp_data.temp[0] = dual_temp_clamp(user_datas.pwm_temp_buf);
    dual_temp_data.temp[1] = dual_temp_clamp(DUAL_TEMP_DEFAULT_2);
    user_datas.pwm_temp_buf = dual_temp_data.temp[0];
}

bool dual_temp_clamp_all()
{
    bool changed = false;
    for (uint8_t i = 0; i < DUAL_TEMP_NUM; i++)
    {
        int16_t v = dual_temp_clamp(dual_temp_data.temp[i]);
        if (v != dual_temp_data.temp[i])
        {
            dual_temp_data.temp[i] = v;
            changed = true;
        }
    }
    int16_t active = dual_temp_clamp(user_datas.pwm_temp_buf);
    if (active != user_datas.pwm_temp_buf)
    {
        user_datas.pwm_temp_buf = active;
        changed = true;
    }
    return changed;
}

void dual_temp_build_record(uint8_t *buf)
{
    uint8_t active = dual_temp_get_active();
    // 当前激活槽以实时设定值为准（App/串口会直接改 pwm_temp_buf）
    dual_temp_data.temp[active] = dual_temp_clamp(user_datas.pwm_temp_buf);
    buf[0] = dual_temp_magic0;
    buf[1] = dual_temp_magic1;
    buf[2] = dual_temp_ver;
    buf[3] = active;
    buf[4] = (uint8_t)(dual_temp_data.temp[0] & 0xFF);
    buf[5] = (uint8_t)((dual_temp_data.temp[0] >> 8) & 0xFF);
    buf[6] = (uint8_t)(dual_temp_data.temp[1] & 0xFF);
    buf[7] = (uint8_t)((dual_temp_data.temp[1] >> 8) & 0xFF);
    uint8_t cs = 0;
    for (uint8_t i = 0; i < 8; i++)
        cs ^= buf[i];
    buf[8] = cs;
}

bool dual_temp_parse_record(const uint8_t *buf)
{
    if (buf[0] != dual_temp_magic0 || buf[1] != dual_temp_magic1 || buf[2] != dual_temp_ver)
        return false;
    uint8_t cs = 0;
    for (uint8_t i = 0; i < 8; i++)
        cs ^= buf[i];
    if (cs != buf[8])
        return false;
    if (buf[3] > 1)
        return false;
    int16_t t0 = (int16_t)((uint16_t)buf[4] | ((uint16_t)buf[5] << 8));
    int16_t t1 = (int16_t)((uint16_t)buf[6] | ((uint16_t)buf[7] << 8));
    dual_temp_data.slot = buf[3];
    dual_temp_data.temp[0] = dual_temp_clamp(t0);
    dual_temp_data.temp[1] = dual_temp_clamp(t1);
    user_datas.pwm_temp_buf = dual_temp_data.temp[dual_temp_data.slot];
    return true;
}
