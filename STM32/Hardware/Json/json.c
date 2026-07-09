#include "json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Kv_t kvs[JSON_MAX_COUNT];
static uint8_t kv_index = 0;
// json解析根对象,返回根对象的指针和长度
uint8_t Json_ParseRoot(const char* json, uint16_t json_len, JsonObj_t* root) {
    const char* p = json;
    if (*p != '{') {
        return 0;
    }
    root->start = p;
    root->len = json_len;
    return 1;
}
// 跳过空格,返回第一个非空格的字符的指针
static const char* Json_SkipSpace(const char* p, const char* end) {
    while (p < end) {
        if (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
            p++;
        } else {
            break;
        }
    }
    return p;
}
// 解析当前对象中这个key对应的值,返回值的指针
// 需要注意的是我们只解析当前对象,不解析子对象中的key,所以我们需要维护这个depth,是1才是当前对象,但是字符串中的{}不参与深度计算
// 并且还需要维护这个key一般是出现在这个字符串中因此还需要判断是否进入字符串中,并且需要跳过一些转义
//  当字符结束的时候,我们需要判断首先这个深度是否是1,其次key是否匹配,如果key对应还需要通过这个:来区分是键值对,
const char* JsonObj_FindKey(const JsonObj_t* obj, const char* key) {
    if (obj == NULL || obj->len == 0 || key == NULL) {
        return NULL;
    }

    int depth = 0, key_len = strlen(key);
    const char* start = strchr(obj->start, '{');  // 这个json对象肯定自带一个{}
    const char* end = obj->start + obj->len;
    if (start == NULL) {
        return NULL;
    }
    depth++;
    int i = start - obj->start + 1;
    int start_string = -1;  // 在字符串中
    while (i < obj->len) {
        if (start_string != -1) {  // 在字符串中
            // 字符串中遇见转义那就是转义字符跳过下一个需要转义的字符
            if (obj->start[i] == '\\') {
                i = i + 2;
                continue;
            }
            if (obj->start[i] == '\"') {  // 字符串的结束
                if (depth == 1) {         ////如果是当前对象
                    int str_len = i - start_string;
                    if (str_len == key_len &&
                        strncmp(obj->start + start_string, key, key_len) == 0) {
                        const char* ret =
                            Json_SkipSpace(obj->start + i + 1, end);
                        if (ret < end && *ret == ':')
                            ret++;
                        else {
                            ret = NULL;
                        }
                        if (ret != NULL) {
                            ret = Json_SkipSpace(ret, end);
                            return ret;
                        }
                    }
                }
                start_string = -1;
            }
            i++;
            continue;
        }
        // 字符串中遇见"那就是字符串的开始
        if (obj->start[i] == '\"') {
            start_string = i + 1;
        }
        if (obj->start[i] == '{') {
            depth++;
        }
        if (obj->start[i] == '}') {
            depth--;
            if (depth == 0) break;
        }
        i++;
    }
    return NULL;
}
// 根据这个FindKey,解析当前对象中这个key对应的值,返回值的指针
// 然后这个值我们需要转换成int类型,还需要知道这个转换后的位置,如果不是,或者},这些一个值的结束符代表解析对象有问题
int JsonObj_GetInt(const JsonObj_t* obj, const char* key, int* value) {
    if (!obj || obj->len == 0 || !key) return 0;
    const char* p = JsonObj_FindKey(obj, key);
    const char* end = obj->start + obj->len;
    if (p == NULL) {
        return 0;
    }
    char* endptr = NULL;
    if (!value) return 0;
    *value = strtol(p, &endptr, 10);
    if (endptr == p) return 0;
    const char* ret = Json_SkipSpace(endptr, end);
    // 如果解析到的不是,或者},说明这个值中还有其他字符,解析失败有问题
    if (ret >= end || (*ret != ',' && *ret != '}')) {
        return 0;
    }
    return 1;
}
// 根据这个FindKey,解析当前对象中这个key对应的值,返回值的指针
// 然后这个值我们需要转换成字符串类型,然后""来判断开始和结束
int JsonObj_GetString(const JsonObj_t* obj, const char* key, char* value,
                      uint16_t len) {
    if (!obj || obj->len == 0 || !key) return 0;
    const char* str_start = JsonObj_FindKey(obj, key);
    const char* end = obj->start + obj->len;
    if (str_start == NULL) {
        return 0;
    }
    str_start = Json_SkipSpace(str_start, end);
    // 找到开始的"字符
    if (*str_start == '\"') {
        str_start++;
    } else {
        return 0;
    }
    // 找到结束的"字符
    const char* str_end = str_start;
    while (str_end < end && *str_end != '\"') {
        if (*str_end == '\\') str_end++;
        str_end++;
    }
    // 如果找到的结束的"字符不是,说明这个值中还有其他字符,解析失败有问题
    if (str_end >= end || *str_end != '\"') return 0;
    int copy_len = str_end - str_start;
    if (!value || !len) return 0;
    if (copy_len >= len) {
        copy_len = len - 1;
    }
    strncpy(value, str_start, copy_len);
    value[copy_len] = '\0';
    return 1;
}
// 根据这个FindKey,解析当前对象中这个key对应的值,返回值的指针
// 然后这个值我们需要转换成float类型,还需要知道这个转换后的位置,如果不是,或者},这些一个值的结束符代表解析对象有问题
int JsonObj_GetFloat(const JsonObj_t* obj, const char* key, float* value) {
    if (!obj || obj->len == 0 || !key) return 0;
    const char* p = JsonObj_FindKey(obj, key);
    const char* end = obj->start + obj->len;
    if (p == NULL) {
        return 0;
    }
    char* endptr = NULL;
    *value = strtod(p, &endptr);
    if (endptr == p) return 0;
    const char* ret = Json_SkipSpace(endptr, end);
    if (ret >= end || (*ret != ',' && *ret != '}')) {
        return 0;
    }

    return 1;
}
// 根据这个FindKey,解析当前对象中这个key对应的值,返回值的指针
// 使用这个depth作为深度,一开始找到第一个{,然后当这个depth为0时,说明这个值是一个对象返回位置
// 这个地方我们需要考虑字符串中的内容我们是不需要看的,因为字符串中的内容我们不需要解析
int JsonObj_GetObj(const JsonObj_t* obj, const char* key, JsonObj_t* value) {
    if (!obj || obj->len == 0 || !key) return 0;
    const char* obj_start = JsonObj_FindKey(obj, key);
    const char* obj_end = obj_start;
    int depth = 0;
    const char* end = obj->start + obj->len;
    uint8_t in_string = 0;  // 有这个{,在字符串中
    if (obj_start == NULL) {
        return 0;
    }
    obj_start = Json_SkipSpace(obj_start, end);
    if (obj_start >= end || *obj_start != '{') {
        return 0;
    }
    depth++;
    while (obj_end < end) {
        if (in_string) {
            if (*obj_end == '\\') {
                obj_end += 2;
                continue;
            }
            if (*obj_end == '\"') {
                in_string = 0;
            }
        } else {
            if (*obj_end == '\"') {
                in_string = 1;
            } else if (*obj_end == '{') {
                depth++;

            } else if (*obj_end == '}') {
                depth--;
                if (depth == 0) {
                    break;
                }
            }
        }
        obj_end++;
    }
    if (obj_end >= end || depth) {
        return 0;
    }
    if (obj_start >= end || *obj_start != '{') return 0;
    value->start = obj_start;
    value->len = obj_end - obj_start + 1;
    return 1;
}
// 属性上报的json字符构造
int Property_Json_Build(char* json, uint16_t json_len, uint16_t id) {
    if (!json || !json_len) return 0;
    if (kv_index == 0) return 0;
    int write_index = 0;
    write_index +=
        sprintf(json + write_index,
                "{\"id\": \"%d\",\"version\": \"1.0\",\"params\": {", id);
    for (int i = 0; i < kv_index; i++) {
        switch (kvs[i].type) {
            case TYPE_INT:
                write_index +=
                    sprintf(json + write_index, "\"%s\": { \"value\": %d }",
                            kvs[i].key, kvs[i].value.value_int);
                break;
            case TYPE_CHAR:
                write_index +=
                    sprintf(json + write_index, "\"%s\": { \"value\": \"%s\" }",
                            kvs[i].key, kvs[i].value.value_char);
                break;
            case TYPE_FLOAT:
                write_index +=
                    sprintf(json + write_index, "\"%s\": { \"value\": %f }",
                            kvs[i].key, kvs[i].value.value_float);
                break;
            default:
                break;
        }
        if (i < kv_index - 1) {
            write_index += sprintf(json + write_index, ",");
        }
    }
    write_index += sprintf(json + write_index, "}}");
    return write_index;
}
// 事件上报的json字符构造
int Event_Json_Build(char* json, uint16_t json_len, uint16_t id,
                     char* event_name) {
    if (!json || !json_len) return 0;
    if (kv_index == 0) return 0;
    int write_index = 0;
    write_index += sprintf(json + write_index,
                           "{\"id\": \"%d\",\"version\": \"1.0\",\"params\": { "
                           "\"%s\": { \"value\": {",
                           id, event_name);
    for (int i = 0; i < kv_index; i++) {
        switch (kvs[i].type) {
            case TYPE_INT:
                write_index += sprintf(json + write_index, "\"%s\": %d ",
                                       kvs[i].key, kvs[i].value.value_int);
                break;
            case TYPE_CHAR:
                write_index += sprintf(json + write_index, "\"%s\" : \"%s\" ",
                                       kvs[i].key, kvs[i].value.value_char);
                break;
            case TYPE_FLOAT:
                write_index += sprintf(json + write_index, "\"%s\": %f ",
                                       kvs[i].key, kvs[i].value.value_float);
                break;
            default:
                break;
        }
        if (i < kv_index - 1) {
            write_index += sprintf(json + write_index, ",");
        }
    }
    write_index += sprintf(json + write_index, "}}}}");
    return write_index;
}

void Kv_Enable(void) { kv_index = 0; }
void Kv_AddInt(const char* key, int value) {
    kvs[kv_index].key = key;
    kvs[kv_index].type = TYPE_INT;
    kvs[kv_index].value.value_int = value;
    kv_index++;
}
void Kv_AddFloat(const char* key, float value) {
    kvs[kv_index].key = key;
    kvs[kv_index].type = TYPE_FLOAT;
    kvs[kv_index].value.value_float = value;
    kv_index++;
}
void Kv_AddChar(const char* key, const char* value) {
    kvs[kv_index].key = key;
    kvs[kv_index].type = TYPE_CHAR;
    kvs[kv_index].value.value_char = value;
    kv_index++;
}
