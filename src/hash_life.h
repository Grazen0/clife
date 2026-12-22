#ifndef CLIFE_HASH_LIFE_H
#define CLIFE_HASH_LIFE_H

#include "life.h"
#include "util.h"
#include <stddef.h>

typedef struct TreeNode TreeNode;

struct TreeNode {
    TreeNode *nw;
    TreeNode *ne;
    TreeNode *sw;
    TreeNode *se;
    Coord top_left;
    size_t level;
    bool alive;
};

typedef struct {
    Life base;
    TreeNode *root;
} HashLife;

HashLife hash_life_init();

HashLife *hash_life_create();

void hash_life_destroy(HashLife *life);

void hash_life_deinit(HashLife *life);

void hash_life_reset(HashLife *life);

bool hash_life_get(const HashLife *life, i64 i, i64 j);

void hash_life_set(HashLife *life, i64 i, i64 j, bool alive);

void hash_life_step(HashLife *life);

#endif
