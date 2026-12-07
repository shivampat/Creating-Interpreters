#include <stdio.h>
#include <string.h>

#include "memory.h"
#include "object.h"
#include "value.h"
#include "vm.h"

#define ALLOCATE_OBJ(type, objectType) \
    (type*)allocateObject(sizeof(type), objectType)

#define ALLOCATE_STRING(length) \
    (ObjString*)allocateObject(sizeof(ObjString) + sizeof(char) * (length), OBJ_STRING)

static Obj* allocateObject(size_t size, ObjType type) {
    Obj* object = (Obj*) reallocate(NULL, 0, size);
    object->type = type;

    object->next = vm.objects;
    vm.objects = object;

    return object;
}

static ObjString* allocateString(char* chars, int length) {
    // ObjString* str = ALLOCATE_OBJ(ObjString, OBJ_STRING);
    ObjString* str = ALLOCATE_STRING(length + 1);


    // Just to get compilation working, we will do some shit
    memcpy(str->chars, chars, length);
    str->chars[length] = '\0';
    str->length = length;
    return str;
}

ObjString* takeString(char* chars, int length) {
    return allocateString(chars, length);
}

ObjString* copyString(const char* chars, int length) {
    ObjString* str = ALLOCATE_STRING(length + 1);
    str->length = length;
    memcpy(str->chars, chars, length);
    str->chars[length] = '\0';

    return str;
}

void printObject(Value value) {
    switch (OBJ_TYPE(value)) {
        case OBJ_STRING:
            printf("%s", AS_CSTRING(value));
            break;
    }
}