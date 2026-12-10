#ifndef MEMORY_H
#define MEMORY_H

#include "langext.h"

structure(MemoryBlock);

structure(MemoryArena){
    size_t min_capacity;
    size_t capacity;
    size_t pointer;
    char* data;
};

structure(AllocatorFreeList){
    MemoryArena arena;
    MemoryBlock* block_list;
    MemoryBlock* free_list;
    MemoryBlock* tail;
};

void* memorySet(void *s,int c,size_t n);
void memoryZero(void *s,size_t n);
void* memoryCopy(void* dest,void* src,size_t n);

void* virtualAllocate(size_t size);
void virtualFree(void* address,size_t size);

void* memoryArenaAllocate(MemoryArena* arena,size_t size);
void* memoryArenaAllocateZero(MemoryArena* arena,size_t size);
void memoryArenaFree(MemoryArena* arena);

void* memoryAllocate(size_t size);
void memoryFree(void* address);
void* memoryAllocateZero(size_t size);

void* allocatorFreeListAlloc(AllocatorFreeList* free_list,size_t size);
void allocatorFreeListFree(AllocatorFreeList* allocator,void* address);
void* allocatorFreeListAllocZero(AllocatorFreeList* free_list,size_t size);

void allocatorFreeListFreeAll(AllocatorFreeList* free_list);

extern MemoryArena g_arena_frame;

#endif

