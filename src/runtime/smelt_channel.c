#include "smelt_channel.h"
#include <stdlib.h>

struct smelt_channel {
    int cap;
};

smelt_channel* smelt_channel_new(int cap) {
    smelt_channel* ch = (smelt_channel*)malloc(sizeof(smelt_channel));
    if (!ch) {
        return 0;
    }
    ch->cap = cap;
    return ch;
}

void smelt_channel_free(smelt_channel* ch) {
    free(ch);
}
