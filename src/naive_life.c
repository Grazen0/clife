#include "naive_life.h"
#include "coord_set.h"
#include "util.h"
#include <stddef.h>
#include <stdlib.h>

static void naive_life_vtbl_deinit(Life *life)
{
    naive_life_deinit((NaiveLife *)life);
}

static void naive_life_vtbl_reset(Life *life)
{
    naive_life_reset((NaiveLife *)life);
}

static bool naive_life_vtbl_get(const Life *life, i64 i, i64 j)
{
    return naive_life_get((const NaiveLife *)life, i, j);
}

static void naive_life_vtbl_set(Life *life, i64 i, i64 j, bool alive)
{
    naive_life_set((NaiveLife *)life, i, j, alive);
}

static void naive_life_vtbl_step(Life *life)
{
    naive_life_step((NaiveLife *)life);
}

static size_t count_neighbors(const NaiveLife *life, i64 i, i64 j)
{
    size_t count = 0;

    for (i64 si = -1; si <= 1; ++si) {
        for (i64 sj = -1; sj <= 1; ++sj) {
            if (si != 0 || sj != 0) {
                Coord c = {i + si, j + sj};
                if (coord_set_contains(&life->alive, c))
                    ++count;
            }
        }
    }

    return count;
}

NaiveLife naive_life_init()
{
    static const LifeVTable VTABLE = {
        .reset = naive_life_vtbl_reset,
        .get = naive_life_vtbl_get,
        .set = naive_life_vtbl_set,
        .step = naive_life_vtbl_step,
        .deinit = naive_life_vtbl_deinit,
    };

    return (NaiveLife){
        .base = {.vtable = &VTABLE},
        .alive = coord_set_init(),
    };
}

NaiveLife *naive_life_create()
{
    NaiveLife *life = calloc(1, sizeof(*life));
    if (life != nullptr)
        *life = naive_life_init();

    return life;
}

void naive_life_destroy(NaiveLife *life)
{
    if (life != nullptr) {
        naive_life_deinit(life);
        free(life);
    }
}

void naive_life_deinit(NaiveLife *life)
{
    naive_life_reset(life);
}

void naive_life_reset(NaiveLife *life)
{
    coord_set_clear(&life->alive);
}

bool naive_life_get(const NaiveLife *life, i64 i, i64 j)
{
    return coord_set_contains(&life->alive, (Coord){i, j});
}

void naive_life_set(NaiveLife *life, i64 i, i64 j, bool alive)
{
    if (alive)
        coord_set_insert(&life->alive, (Coord){i, j});
    else
        coord_set_remove(&life->alive, (Coord){i, j});
}

void naive_life_step(NaiveLife *life)
{
    CoordSet affected = coord_set_init();

    CoordSetIter iter = coord_set_iter_init(&life->alive);

    Coord *coord = {};
    while ((coord = coord_set_iter_next(&iter)) != nullptr) {
        for (i64 si = -1; si <= 1; ++si) {
            for (i64 sj = -1; sj <= 1; ++sj) {
                coord_set_insert(&affected,
                                 (Coord){coord->i + si, coord->j + sj});
            }
        }
    }

    CoordSet new_alive = coord_set_init();
    CoordSetIter affected_iter = coord_set_iter_init(&affected);

    while ((coord = coord_set_iter_next(&affected_iter)) != nullptr) {
        bool alive = coord_set_contains(&life->alive, *coord);
        size_t n = count_neighbors(life, coord->i, coord->j);

        bool alive_next = alive ? (n >= 2 && n <= 3) : n == 3;
        if (alive_next)
            coord_set_insert(&new_alive, *coord);
    }

    coord_set_deinit(&life->alive);
    life->alive = new_alive;

    coord_set_deinit(&affected);
}
