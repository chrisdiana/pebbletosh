#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
bool persist_exists(uint32_t key);
int persist_read_data(uint32_t key, void *buffer, size_t size);
int persist_write_data(uint32_t key, const void *buffer, size_t size);
int persist_delete(uint32_t key);
