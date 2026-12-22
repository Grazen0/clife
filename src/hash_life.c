
#include "hash_life.h"
#include "util.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>

static void hash_life_vtbl_deinit(Life *life)
{
    hash_life_deinit((HashLife *)life);
}

static void hash_life_vtbl_reset(Life *life)
{
    hash_life_reset((HashLife *)life);
}

static bool hash_life_vtbl_get(const Life *life, i64 i, i64 j)
{
    return hash_life_get((const HashLife *)life, i, j);
}

static void hash_life_vtbl_set(Life *life, i64 i, i64 j, bool alive)
{
    hash_life_set((HashLife *)life, i, j, alive);
}

static void hash_life_vtbl_step(Life *life)
{
    hash_life_step((HashLife *)life);
}

static TreeNode node_init_leaf(Coord top_left, size_t level, bool alive)
{
    return (TreeNode){
        .nw = nullptr,
        .ne = nullptr,
        .sw = nullptr,
        .se = nullptr,
        .top_left = top_left,
        .level = level,
        .alive = alive,
    };
}

static TreeNode node_init_internal(TreeNode *nw, TreeNode *ne, TreeNode *sw,
                                   TreeNode *se)
{
    assert(nw != nullptr);
    assert(ne != nullptr);
    assert(sw != nullptr);
    assert(se != nullptr);

    assert(nw->level == ne->level);
    assert(nw->level == sw->level);
    assert(nw->level == se->level);

    return (TreeNode){
        .nw = nw,
        .ne = ne,
        .sw = sw,
        .se = se,
        .top_left = nw->top_left,
        .level = nw->level + 1,
        .alive = false, // doesn't matter
    };
}

static TreeNode *node_create_leaf(Coord top_left, size_t level, bool alive)
{
    TreeNode *node = calloc(1, sizeof(*node));
    if (node != nullptr)
        *node = node_init_leaf(top_left, level, alive);

    return node;
}

static TreeNode *node_create_internal(TreeNode *nw, TreeNode *ne, TreeNode *sw,
                                      TreeNode *se)
{
    TreeNode *node = calloc(1, sizeof(*node));
    if (node != nullptr)
        *node = node_init_internal(nw, ne, sw, se);

    return node;
}

static void node_destroy(TreeNode *node);

static void node_deinit(TreeNode *node)
{
    assert(node != nullptr);

    node_destroy(node->nw);
    node_destroy(node->ne);
    node_destroy(node->sw);
    node_destroy(node->se);

    node->nw = nullptr;
    node->ne = nullptr;
    node->sw = nullptr;
    node->se = nullptr;
}

static void node_destroy(TreeNode *node)
{
    if (node != nullptr) {
        node_deinit(node);
        free(node);
    }
}

static i64 node_side_len(const TreeNode *node)
{
    assert(node->level < (CHAR_BIT * sizeof(node->level)) - 1);
    return 1ULL << node->level;
}

static inline bool node_is_leaf(const TreeNode *node)
{
    return node->nw == nullptr;
}

static inline Coord node_bottom_right(const TreeNode *node)
{
    size_t side_len = node_side_len(node);

    return (Coord){
        .i = node->top_left.i + side_len,
        .j = node->top_left.j + side_len,
    };
}

static bool node_contains(const TreeNode *node, i64 i, i64 j)
{
    assert(node != nullptr);

    i64 side_len = node_side_len(node);
    return i >= node->top_left.i && i < node->top_left.i + side_len &&
           j >= node->top_left.j && j < node->top_left.j + side_len;
}

static bool node_get(const TreeNode *node, i64 i, i64 j)
{
    assert(node != nullptr);

    if (!node_contains(node, i, j))
        return false;

    while (!node_is_leaf(node)) {
        if (node_contains(node->nw, i, j))
            node = node->nw;
        else if (node_contains(node->ne, i, j))
            node = node->ne;
        else if (node_contains(node->sw, i, j))
            node = node->sw;
        else if (node_contains(node->se, i, j))
            node = node->se;
        else
            unreachable();
    }

    return node->alive;
}

static void node_split(TreeNode *node)
{
    assert(node_is_leaf(node));
    assert(node->level > 0);

    size_t child_side_len = node_side_len(node) / 2;

    Coord nw = node->top_left;
    Coord ne = {nw.i, nw.j + child_side_len};
    Coord sw = {nw.i + child_side_len, nw.j};
    Coord se = {nw.i + child_side_len, nw.j + child_side_len};

    node->nw = node_create_leaf(nw, node->level - 1, node->alive);
    node->ne = node_create_leaf(ne, node->level - 1, node->alive);
    node->sw = node_create_leaf(sw, node->level - 1, node->alive);
    node->se = node_create_leaf(se, node->level - 1, node->alive);
}

static void node_compact(TreeNode *node)
{
    if (node_is_leaf(node))
        return;

    if (node_is_leaf(node->nw) && node_is_leaf(node->ne) &&
        node_is_leaf(node->sw) && node_is_leaf(node->se)) {
        Coord tl = node->nw->top_left;
        size_t child_level = node->nw->level;
        bool alive = node->nw->alive;

        if (alive == node->ne->alive && alive == node->sw->alive &&
            alive == node->se->alive) {
            node_deinit(node);
            *node = node_init_leaf(tl, child_level + 1, alive);
        }
    }
}

static void node_set_containing(TreeNode *node, i64 i, i64 j, bool alive)
{
    assert(node_contains(node, i, j));

    if (node->level == 0) {
        assert(node_is_leaf(node));
        node->alive = alive;
        return;
    }

    if (node_is_leaf(node))
        node_split(node);

    assert(!node_is_leaf(node));

    if (node_contains(node->nw, i, j))
        node_set_containing(node->nw, i, j, alive);
    else if (node_contains(node->ne, i, j))
        node_set_containing(node->ne, i, j, alive);
    else if (node_contains(node->sw, i, j))
        node_set_containing(node->sw, i, j, alive);
    else if (node_contains(node->se, i, j))
        node_set_containing(node->se, i, j, alive);
    else
        unreachable();

    node_compact(node);
}

static void node_set(TreeNode **node, i64 i, i64 j, bool alive)
{
    while (!node_contains(*node, i, j)) {
        Coord tl = (*node)->top_left;
        Coord br = node_bottom_right(*node);

        size_t side_len = node_side_len(*node);

        Coord c11 = {tl.i - side_len, tl.j - side_len};
        Coord c12 = {tl.i - side_len, tl.j};
        Coord c13 = {tl.i - side_len, tl.j + side_len};
        Coord c21 = {tl.i, tl.j - side_len};
        Coord c23 = {tl.i, tl.j + side_len};
        Coord c31 = {tl.i + side_len, tl.j - side_len};
        Coord c32 = {tl.i + side_len, tl.j};
        Coord c33 = {tl.i + side_len, tl.j + side_len};

        size_t level = (*node)->level;

        if (i >= br.i && j >= br.j) {
            *node =
                node_create_internal(*node, node_create_leaf(c23, level, false),
                                     node_create_leaf(c32, level, false),
                                     node_create_leaf(c33, level, false));
        } else if (i >= br.i) {
            *node =
                node_create_internal(node_create_leaf(c21, level, false), *node,
                                     node_create_leaf(c31, level, false),
                                     node_create_leaf(c32, level, false));
        } else if (j >= br.j) {
            *node =
                node_create_internal(node_create_leaf(c12, level, false),
                                     node_create_leaf(c13, level, false), *node,
                                     node_create_leaf(c23, level, false));
        } else {
            *node = node_create_internal(node_create_leaf(c11, level, false),
                                         node_create_leaf(c12, level, false),
                                         node_create_leaf(c21, level, false),
                                         *node);
        }

        assert(*node != nullptr);
        node_compact(*node);
    }

    node_set_containing(*node, i, j, alive);
}

HashLife hash_life_init()
{
    static const LifeVTable VTABLE = {
        .reset = hash_life_vtbl_reset,
        .get = hash_life_vtbl_get,
        .set = hash_life_vtbl_set,
        .step = hash_life_vtbl_step,
        .deinit = hash_life_vtbl_deinit,
    };

    return (HashLife){
        .base = {.vtable = &VTABLE},
        .root = nullptr,
    };
}

HashLife *hash_life_create()
{
    HashLife *life = calloc(1, sizeof(*life));
    if (life != nullptr)
        *life = hash_life_init();

    return life;
}

void hash_life_destroy(HashLife *life)
{
    if (life != nullptr) {
        hash_life_deinit(life);
        free(life);
    }
}

void hash_life_deinit(HashLife *life)
{
    hash_life_reset(life);
}

void hash_life_reset(HashLife *life)
{
    node_destroy(life->root);
    life->root = nullptr;
}

bool hash_life_get(const HashLife *life, i64 i, i64 j)
{
    if (life->root == nullptr)
        return false;

    return node_get(life->root, i, j);
}

void hash_life_set(HashLife *life, i64 i, i64 j, bool alive)
{
    if (life->root == nullptr) {
        if (alive)
            life->root = node_create_leaf((Coord){i, j}, 0, alive);
    } else {
        node_set(&life->root, i, j, alive);

        if (node_is_leaf(life->root) && !life->root->alive) {
            node_destroy(life->root);
            life->root = nullptr;
        }
    }
}

void hash_life_step(HashLife *life)
{
}
