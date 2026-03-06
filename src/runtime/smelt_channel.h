#ifndef SMELT_RUNTIME_CHANNEL_H
#define SMELT_RUNTIME_CHANNEL_H

typedef struct smelt_channel smelt_channel;

smelt_channel* smelt_channel_new(int cap);
void smelt_channel_free(smelt_channel* ch);

#endif
