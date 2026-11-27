/* value.h - the tagged union that holds every Chatty value (guide section 5). */
#ifndef VALUE_H
#define VALUE_H

typedef enum { V_NUMBER, V_TEXT, V_BOOL, V_LIST, V_NOTHING } ValueType;

/* One struct for all types; the 'type' tag says which fields are in use.
   Ownership rule: a Value owns its text / list items. Assigning a value
   somewhere else means making a deep copy (val_copy). */
typedef struct Value {
    ValueType type;
    double number;          /* V_NUMBER */
    int boolean;            /* V_BOOL: 1 = yeah, 0 = nope */
    char *text;             /* V_TEXT: owned, null-terminated */
    struct Value *items;    /* V_LIST: owned array of values */
    int count;              /* V_LIST: how many items are in use */
    int capacity;           /* V_LIST: size of the items array */
} Value;

Value val_number(double n);
Value val_bool(int b);
Value val_text(const char *s);        /* copies s */
Value val_text_take(char *s);         /* takes ownership of a malloc'd s */
Value val_nothing(void);
Value val_list(void);                 /* a new empty list */

void  list_append(Value *list, Value item);   /* list takes ownership of item */
Value val_copy(const Value *v);               /* deep copy */
void  val_free(Value *v);
int   val_equal(const Value *a, const Value *b);
const char *val_type_name(const Value *v);    /* for error messages */
char *val_to_text(const Value *v);            /* new malloc'd string, as show prints it */

#endif
