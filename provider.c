/* SPDX-License-Identifier: MIT */
#include <bst.h>
#include "provider_io.h"
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "voices")) {
        for (int voice = 1; voice <= 6; ++voice) printf("voice-%d\tVoice %d\n", voice, voice);
        return 0;
    }
    int rate;
    if (argc != 4 || strcmp(argv[1], "synthesize") || provider_rate(argv[3], &rate) < 0 ||
        strlen(argv[2]) != 7 || strncmp(argv[2], "voice-", 6) || argv[2][6] < '1' || argv[2][6] > '6') return 2;
    char text[32769];
    if (provider_text(text, sizeof text, 1) < 0) { fputs("bestspeech: invalid or oversized UTF-8 input\n", stderr); return 2; }
    /* 2006 builds have voice_span=0: changing their voice number is an alias.
     * The 1995 English build has six actual native acoustic voice tables. */
    bst *engine = bst_open("1995");
    if (!engine) { fputs("bestspeech: cannot open embedded 1995 English tables\n", stderr); return 1; }
    bst_set(engine, "voice", argv[2][6] - '0');
    /* The engine's signed rate is percent duration adjustment, not WPM.
     * At the shared 145-WPM reference, use the authentic rate-zero duration.
     * Inverse scaling changes frame durations without shifting pitch. */
    bst_set(engine, "rate", (14500 + rate / 2) / rate - 100);
    long wanted = bst_length(engine, text);
    if (wanted < 0 || wanted > 11025L * 600) { bst_close(engine); return 1; }
    int16_t *pcm = malloc((size_t)(wanted ? wanted : 1) * sizeof *pcm);
    if (!pcm) { bst_close(engine); return 1; }
    long count = bst_say(engine, text, pcm, wanted);
    int failed = count < 0 || provider_wav(pcm, (size_t)(count < 0 ? 0 : count), bst_rate(engine)) < 0;
    free(pcm); bst_close(engine);
    return failed ? 1 : 0;
}
