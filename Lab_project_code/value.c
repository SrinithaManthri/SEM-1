/* value.c - creating, copying, comparing and printing Chatty values. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "value.h"
#include "common.h"

/* A blank value of the given type with everything zeroed. */
static Value blank(ValueType type) {
    Value v;
    memset(&v, 0, sizeof v);
    v.type = type;
    return v;
}

Value val_number(double n) { Value v = blank(V_NUMBER); v.number = n; return v; }
Value val_bool(int b)      { Value v = blank(V_BOOL);   v.boolean = b ? 1 : 0; return v; }
Value val_nothing(void)    { return blank(V_NOTHING); }
Value val_list(void)       { return blank(V_LIST); }

Value val_text(const char *s) {
    Value v = blank(V_TEXT);
    v.text = xstrdup(s);
    return v;
}

Value val_text_take(char *s) {
    Value v = blank(V_TEXT);
    v.text = s;
    return v;
}

void list_append(Value *list, Value item) {
    if (list->count == list->capacity) {
        list->capacity = list->capacity ? list->capacity * 2 : 4;
        list->items = xrealloc(list->items, sizeof(Value) * (size_t)list->capacity);
    }
    list->items[list->count++] = item;
}

Value val_copy(const Value *v) {
    Value c = *v;                       /* copies numbers, bools and the tag */
    if (v->type == V_TEXT) {
        c.text = xstrdup(v->text);
    } else if (v->type == V_LIST) {
        c.capacity = v->count > 0 ? v->count : 4;
        c.items = xmalloc(sizeof(Value) * (size_t)c.capacity);
        for (int i = 0; i < v->count; i++)
            c.items[i] = val_copy(&v->items[i]);   /* lists may nest */
    }
    return c;
}

void val_free(Value *v) {
    if (v->type == V_TEXT) {
        free(v->text);
    } else if (v->type == V_LIST) {
        for (int i = 0; i < v->count; i++) val_free(&v->items[i]);
        free(v->items);
    }
    *v = val_nothing();
}

int val_equal(const Value *a, const Value *b) {
    if (a->type != b->type) return 0;   /* different types are never equal */
    switch (a->type) {
        case V_NUMBER:  return a->number == b->number;
        case V_TEXT:    return strcmp(a->text, b->text) == 0;
        case V_BOOL:    return a->boolean == b->boolean;
        case V_NOTHING: return 1;
        case V_LIST:
            if (a->count != b->count) return 0;
            for (int i = 0; i < a->count; i++)
                if (!val_equal(&a->items[i], &b->items[i])) return 0;
            return 1;
    }
    return 0;
}

const char *val_type_name(const Value *v) {
    switch (v->type) {
        case V_NUMBER:  return "a number";
        case V_TEXT:    return "text";
        case V_BOOL:    return "yes/no";
        case V_LIST:    return "a list";
        case V_NOTHING: return "nothing";
    }
    return "something";
}

/* ---- turning values into text (used by show, +, and list printing) ---- */

/* A tiny growable string, used while printing lists. */
typedef struct { char *data; int len; int cap; } StrBuf;

static void sb_add(StrBuf *sb, const char *s) {
    int n = (int)strlen(s);
    if (sb->len + n + 1 > sb->cap) {
        sb->cap = (sb->len + n + 1) * 2;
        sb->data = xrealloc(sb->data, (size_t)sb->cap);
    }
    memcpy(sb->data + sb->len, s, (size_t)n + 1);
    sb->len += n;
}

/* Whole numbers print without a decimal part (5, not 5.0). */
static void format_number(double x, char *buf, size_t size) {
    if (x == 0)                                   snprintf(buf, size, "0");   /* also hides -0 */
    else if (x == floor(x) && fabs(x) < 1e18)     snprintf(buf, size, "%.0f", x);
    else                                          snprintf(buf, size, "%.10g", x);
}

static void append_value(StrBuf *sb, const Value *v) {
    char num[64];
    switch (v->type) {
        case V_NUMBER:
            format_number(v->number, num, sizeof num);
            sb_add(sb, num);
            break;
        case V_TEXT:    sb_add(sb, v->text); break;             /* no quotes */
        case V_BOOL:    sb_add(sb, v->boolean ? "yeah" : "nope"); break;
        case V_NOTHING: sb_add(sb, "nothing"); break;
        case V_LIST:
            sb_add(sb, "[");
            for (int i = 0; i < v->count; i++) {
                if (i > 0) sb_add(sb, ", ");
                append_value(sb, &v->items[i]);
            }
            sb_add(sb, "]");
            break;
    }
}

char *val_to_text(const Value *v) {
    StrBuf sb = { NULL, 0, 0 };
    sb_add(&sb, "");                    /* make sure data is allocated */
    append_value(&sb, v);
    return sb.data;
}
