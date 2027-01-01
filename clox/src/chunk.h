#ifndef clox_chunk_h
#define clox_chunk_h

#include "common.h"
#include "table.h"
#include "value.h"

typedef enum {
    OP_RETURN,
    OP_CONSTANT,
    OP_NIL,
    OP_TRUE,
    OP_FALSE,
    OP_CONSTANT_LONG,
    OP_NEGATE,
    OP_EQUAL,
    OP_PRINT,
    OP_GREATER,
    OP_LESS,
    OP_ADD,
    OP_SET_GLOBAL,
    OP_GET_GLOBAL,
    OP_SET_LOCAL,
    OP_GET_LOCAL,
    OP_DEFINE_GLOBAL,
    OP_POP,
    OP_SUBTRACT,
    OP_JUMP,
    OP_JUMP_IF_FALSE,
    OP_LOOP,
    OP_MULTIPLY,
    OP_NOT,
    OP_DIVIDE
} OpCode;

typedef struct {
    int lineNum;
    int firstOffset;
} LineGroup;

typedef struct {
    int count;
    int capacity;
    LineGroup* groups;
} LineArray;

typedef struct {
    int count;
    int capacity;
    uint8_t* code;
    LineArray lines;
    Table strings;
    ValueArray constants;
} Chunk;

void initChunk(Chunk* chunk);
void writeChunk(Chunk* chunk, uint8_t byte, int line);
void freeChunk(Chunk* chunk);
void writeConstant(Chunk* chunk, Value value, int line);
int addConstant(Chunk* chunk, Value value);
void initLineArray(LineArray* lines);
int addLine(Chunk* chunk, uint8_t offset, int line);
void freeLineArray(LineArray* lines);
int getLine(Chunk* chunk, uint8_t offset);

#endif