#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "common.h"
#include "memory.h"
#include "object.h"
#include "compiler.h"
#include "vm.h"
#include "debug.h"
#include "value.h"

VM vm;

static void resetStack() {
    vm.stackTop = vm.stack;
}

static void runtimeError(const char* format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputs("\n", stderr);

    size_t instruction = vm.ip - vm.chunk->code - 1;
    int line = getLine(vm.chunk, (uint8_t) instruction);
    fprintf(stderr, "[line %d] in script\n", line);
    resetStack();
}

static void initStack() {
    vm.stackSize = STACK_START_SIZE;
    // vm.stackCount = 0;
    vm.stack = GROW_ARRAY(Value, vm.stack, 0, STACK_START_SIZE);
}

void initVM() {
    initStack();
    resetStack();
    initTable(&vm.globals);
    initTable(&vm.strings);
    vm.objects = NULL;
}

void freeVM() {
    FREE_ARRAY(Value, vm.stack, vm.stackSize);
    vm.stackSize = 0;
    // vm.stackCount = 0;
    vm.stack = NULL;
    vm.stackTop = NULL;
    freeTable(&vm.strings);
    freeTable(&vm.globals);
    freeObjects();
}

static inline uint32_t readLongByte() {
    #define READ_BYTE() (*vm.ip++)

    uint8_t p1 = READ_BYTE();
    uint8_t p2 = READ_BYTE();
    uint8_t p3 = READ_BYTE();

    #undef READ_BYTE
    printf("READ_LONG_BYTE %d", (p1 << 16) | (p2 << 8) | p3);

    return (p1 << 16) | (p2 << 8) | p3;
}

void push(Value value) {
    // Resize the stack first, if necessary
    if (vm.stackSize < vm.stackTop - vm.stack + 1) {
        #ifdef DEBUG_TRACE_EXECUTION
            printf("Resizing stack.\n");
        #endif 

        int oldCapacity = vm.stackSize;
        int newCapacity = GROW_CAPACITY(oldCapacity);
        int stackCount = vm.stackTop - vm.stack;
        vm.stack = GROW_ARRAY(Value, vm.stack, oldCapacity, newCapacity);
        // vm.stackTop = &vm.stack[vm.stackCount];
        vm.stackTop = &vm.stack[stackCount];
        vm.stackSize = newCapacity;
    }

    *vm.stackTop = value;
    vm.stackTop++;
    // vm.stackCount++;
}

Value pop() {
    vm.stackTop--;
    // vm.stackCount--;
    return *vm.stackTop;
}

static Value peek(int distance) {
    return vm.stackTop[-1 - distance];
    // stopped at implementing runtime Error
}

static bool isFalsey(Value value) {
    return IS_NIL(value) || (IS_BOOL(value) && !AS_BOOL(value));
}

static void concatenate() {
    ObjString* b = AS_STRING(pop());
    ObjString* a = AS_STRING(pop());

    int length = a->length + b->length;
    char* chars = ALLOCATE(char, length + 1);
    memcpy(chars, a->chars, a->length);
    memcpy(chars + a->length, b->chars, b->length);
    chars[length] = '\0';

    ObjString* result = takeString(chars, length);
    push(OBJ_VAL(result));

}

static InterpreterResult run() {
    #define READ_BYTE() (*vm.ip++)
    #define READ_CONSTANT() (vm.chunk->constants.values[READ_BYTE()])
    #define READ_SHORT() \
        (vm.ip += 2, (uint16_t)((vm.ip[-2] << 8) | vm.ip[-1]))
    #define READ_CONSTANT_LONG() (vm.chunk->constants.values[readLongByte()])
    #define READ_STRING() (AS_STRING(READ_CONSTANT()))
    // This could be where we expand support for OP_GREATER, OP_LESS, and OP_EQUAL to support strings like in jlox
    #define BINARY_OP(valueType, op) \
        do { \
            if (!IS_NUMBER(peek(0)) || !IS_NUMBER(peek(1))) { \
                runtimeError("Operands must be numbers."); \
                return INTERPRET_RUNTIME_ERROR; \
            } \
            double b = AS_NUMBER(pop()); \
            double a = AS_NUMBER(pop()); \
            push(valueType(a op b)); \
        } while(false)

    for (;;) {
        #ifdef DEBUG_TRACE_EXECUTION
            printf("            ");
            for (Value* slot = vm.stack; slot < vm.stackTop; slot++) {
                printf("[ ");
                printValue(*slot);
                printf(" ]");
            }
            printf("\n");

            disassembleInstruction(vm.chunk, 
                                (int)(vm.ip - vm.chunk->code));

            // printf("            ");
            // for (int i = 0; i < vm.strings.capacity; i++) {
            //     Entry e = vm.strings.entries[i];
            //     if (e.key == NULL) continue;
            //     printf("[ ");
            //     printf("%s ", e.key->chars);
            //     printf(" ]");
            // }
            // printf("\n");
        #endif

        uint8_t instruction;
        switch (instruction = READ_BYTE()) {
            case OP_RETURN: {
                return INTERPRET_OK;
            }
            case OP_PRINT: {
                printValue(pop());
                printf("\n");
                break;
            }
            case OP_CONSTANT: {
                Value constant = READ_CONSTANT();
                push(constant);
                // printValue(constant);
                // printf("\n");
                break;
            }
            case OP_CONSTANT_LONG: {
                Value constant = READ_CONSTANT_LONG();
                push(constant);
                // printValue(constant);
                // printf("\n");
                break;
            }
            case OP_POP: {
                pop();
                break;
            }
            case OP_DEFINE_GLOBAL: {
                ObjString* name = READ_STRING();
                tableSet(&vm.globals, name, peek(0));
                pop();
                break;
            }
            case OP_GET_GLOBAL: {
                ObjString* name = READ_STRING();
                Value value;
                if (!tableGet(&vm.globals, name, &value)) {
                    runtimeError("Undefined global variable '%s'!", name->chars);
                    return INTERPRET_RUNTIME_ERROR;
                }
                push(value);
                break;
            }
            case OP_SET_GLOBAL: {
                ObjString* name = READ_STRING();
                if (tableSet(&vm.globals, name, peek(0))) {
                    tableDelete(&vm.globals, name);
                    runtimeError("Undefined variable '%s'!", name->chars);
                    return INTERPRET_RUNTIME_ERROR;
                }
                break;
            }
            case OP_GET_LOCAL: {
                uint8_t slot = READ_BYTE();
                push(vm.stack[slot]);
                break;
            }
            case OP_SET_LOCAL: {
                uint8_t slot = READ_BYTE();
                vm.stack[slot] = peek(0);
                break;
            }
            case OP_JUMP: {
                uint16_t offset = READ_SHORT();
                vm.ip += offset;
                break;
            }
            case OP_JUMP_IF_FALSE: {
                uint16_t offset = READ_SHORT();
                if (isFalsey(peek(0))) vm.ip += offset;
                break;
            }
            case OP_LOOP: {
                uint16_t offset = READ_SHORT();
                vm.ip -= offset;
                break;
            }
            case OP_NEGATE: {
                // push(-pop());
                if (!IS_NUMBER(peek(0))) {
                    runtimeError("Operand must be a number!");
                    return INTERPRET_RUNTIME_ERROR;
                }

                (vm.stackTop - 1)->as.number *= -1;
                break;
            }
            case OP_EQUAL: {
                Value b = pop();
                Value a = pop();
                push(BOOL_VAL(valuesEqual(a, b)));
                break;
            }
            case OP_GREATER: BINARY_OP(BOOL_VAL, >); break;
            case OP_LESS: BINARY_OP(BOOL_VAL, <); break;
            case OP_NOT: push(BOOL_VAL(isFalsey(pop()))); break;
            case OP_ADD: {
                if (IS_NUMBER(peek(0)) && IS_NUMBER(peek(1))) {
                    BINARY_OP(NUMBER_VAL, +); break;
                }
                else if (IS_STRING(peek(0)) && IS_STRING(peek(1))) {
                    concatenate();
                }
                else {
                    runtimeError(
                        "Operands must both be of the same type (strings or numbers only)"
                    );
                    return INTERPRET_RUNTIME_ERROR;
                }
                break;
            }
            case OP_SUBTRACT: BINARY_OP(NUMBER_VAL, -); break;
            case OP_MULTIPLY: BINARY_OP(NUMBER_VAL, *); break;
            case OP_DIVIDE: BINARY_OP(NUMBER_VAL, /); break;
        }
    }

    #undef READ_SHORT
    #undef BINARY_OP
    #undef READ_CONSTANT_LONG
    #undef READ_CONSTANT
    #undef READ_BYTE
}

InterpreterResult interpret(const char* source) {
    Chunk chunk;
    initChunk(&chunk);

    if (!compile(source, &chunk)) { 
        freeChunk(&chunk);
        return INTERPRET_COMPILE_ERROR;
    }

    vm.chunk = &chunk;
    vm.ip = vm.chunk->code;

    InterpreterResult result = run();

    freeChunk(&chunk);
    return result;
}