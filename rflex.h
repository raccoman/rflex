#ifndef RFLEX_H
#define RFLEX_H

#include <stddef.h>

#define RFLEX_ROW 0
#define RFLEX_COL 1

typedef struct s_rlayout {
    int x;
    int y;
    int width;
    int height;

    int gap;
    int padding;
    size_t size;
    short direction;
} t_rlayout;

typedef struct s_rflex_item {
    int basis;
    int grow;
} t_rflex_item;


typedef struct s_rflex {
    t_rlayout layout;
    const t_rflex_item *items;
    size_t count;
} t_rflex;

static inline t_rlayout rlayout_new(const int width, const int height, const int x, const int y) {
    return (t_rlayout){
        .x = x,
        .y = y,
        .width = width,
        .height = height,
        .gap = 0,
        .padding = 0,
        .size = 1,
        .direction = RFLEX_ROW
    };
}

static inline t_rlayout rlayout_inset(t_rlayout *layout, const int padding) {
    t_rlayout out = *layout;
    out.x += padding;
    out.y += padding;
    out.width -= padding * 2;
    out.height -= padding * 2;

    if (out.width < 0) out.width = 0;
    if (out.height < 0) out.height = 0;
    return out;
}

static inline t_rlayout rlayout_flex(t_rlayout parent, const int padding, const int gap,
                                     const short direction) {
    t_rlayout layout = rlayout_inset(&parent, padding);
    layout.padding = padding;
    layout.gap = gap;
    layout.direction = direction;
    return layout;
}

static inline t_rflex_item rflex_px(const int basis) {
    return (t_rflex_item){
        .basis = basis,
        .grow = 0
    };
}

static inline t_rflex_item rflex_grow(const int grow) {
    return (t_rflex_item){
        .basis = 0,
        .grow = grow
    };
}

static inline t_rflex_item rflex_item(const int basis, const int grow) {
    return (t_rflex_item){
        .basis = basis,
        .grow = grow
    };
}

static inline int rlayout_main_size(const t_rlayout *layout) {
    return layout->direction == RFLEX_ROW ? layout->width : layout->height;
}

static inline int rlayout_cross_size(const t_rlayout *layout) {
    return layout->direction == RFLEX_ROW ? layout->height : layout->width;
}

static inline t_rlayout rlayout_at(
    const t_rlayout *layout,
    const t_rflex_item *items,
    const size_t count,
    const size_t index
) {
    if (!layout || !items || count == 0 || index >= count) {
        return rlayout_new(0, 0, 0, 0);
    }

    const int total_gap = layout->gap * (int) (count - 1);
    const int main_size = rlayout_main_size(layout);
    const int cross_size = rlayout_cross_size(layout);

    int total_basis = 0;
    int total_grow = 0;

    for (size_t i = 0; i < count; ++i) {
        if (items[i].basis > 0) {
            total_basis += items[i].basis;
        }
        if (items[i].grow > 0) {
            total_grow += items[i].grow;
        }
    }

    int free_space = main_size - total_basis - total_gap;
    if (free_space < 0) free_space = 0;

    int cursor = 0;

    for (size_t i = 0; i < count; ++i) {
        int item_main = 0;

        if (items[i].basis > 0) {
            item_main = items[i].basis;
        } else if (items[i].grow > 0 && total_grow > 0) {
            item_main = free_space * items[i].grow / total_grow;
        }

        if (items[i].basis <= 0 && items[i].grow > 0 && total_grow > 0) {
            int used_before = 0;
            int grow_before = 0;

            for (size_t j = 0; j < i; ++j) {
                if (items[j].basis <= 0 && items[j].grow > 0) {
                    used_before += free_space * items[j].grow / total_grow;
                    grow_before += items[j].grow;
                }
            }

            const int exact_until_now = free_space * (grow_before + items[i].grow) / total_grow;
            item_main = exact_until_now - used_before;
        }

        if (i == index) {
            if (layout->direction == RFLEX_ROW) {
                return (t_rlayout){
                    .x = layout->x + cursor,
                    .y = layout->y,
                    .width = item_main,
                    .height = cross_size,
                    .gap = 0,
                    .padding = 0,
                    .direction = RFLEX_ROW
                };
            } else {
                return (t_rlayout){
                    .x = layout->x,
                    .y = layout->y + cursor,
                    .width = cross_size,
                    .height = item_main,
                    .gap = 0,
                    .padding = 0,
                    .direction = RFLEX_COL
                };
            }
        }

        cursor += item_main;
        if (i + 1 < count) {
            cursor += layout->gap;
        }
    }

    return rlayout_new(0, 0, 0, 0);
}

static inline t_rflex rflex(const t_rlayout parent, const int padding, const int gap, const short dir,
                            const t_rflex_item *items, const size_t count) {
    return (t_rflex){
        .layout = rlayout_flex(parent, padding, gap, dir),
        .items = items,
        .count = count
    };
}

static inline t_rlayout rflex_at(const t_rflex *flex, const size_t index) {
    return rlayout_at(&flex->layout, flex->items, flex->count, index);
}

#endif // RFLEX_H
