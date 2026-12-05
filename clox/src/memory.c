#include <stdlib.h>
#include "memory.h"
#include "vm.h"

void* reallocate(void* pointer, size_t oldSize, size_t newSize) {
    if (newSize == 0) {
        free(pointer);
        return NULL;
    }

    void* new_pointer = realloc(pointer, newSize);
    if (new_pointer == NULL) exit(1);
    return new_pointer;
}

void freeObject(Obj* object) {
    switch (object->type) {
        case OBJ_STRING: {
            ObjString* string = (ObjString*) object;
            FREE_ARRAY(char, string->chars, string->length, + 1);
            FREE(ObjString, object);
            break;
        }
    }
}

void freeObjects() {
    for (Obj* object = vm.objects; object != NULL; object = object->next) {
        freeObject(object);
    }
}