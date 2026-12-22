#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspaudio.h>
#include <pspaudiolib.h>
#include <psputils.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>

PSP_MODULE_INFO("BREDOGEN", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static const char *ROOT = "ms0:/PSP/GAME/BREDOGEN/data/";
static char corpus[65536];
static char tokens[8192][48];
static int tokenCount = 0;
static int voiceOn = 1;
static int glitchesOn = 1;
static int exiting = 0;
static int audioChannel = -1;

static unsigned int rngState = 0x6D2B79F5;
static unsigned int rnd() {
    rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5;
    return rngState;
}
static void seedRandom() {
    rngState ^= (unsigned int)sceKernelGetSystemTimeLow();
    if (!rngState) rngState = 1;
}
static void cleanToken(char *s) {
    int n = (int)strlen(s);
    while (n > 0 && (s[n-1] == '.' || s[n-1] == ',' || s[n-1] == '!' || s[n-1] == '?' || s[n-1] == ':' || s[n-1] == ';' || s[n-1] == '"' || s[n-1] == ')' || s[n-1] == ']')) s[--n] = 0;
    int i = 0;
    while (s[i] == '(' || s[i] == '"' || s[i] == '[') i++;
    if (i) memmove(s, s+i, strlen(s+i)+1);
}
static unsigned int wordHash(const char *s) {
    unsigned int h = 2166136261u;
    while (*s) { unsigned char c = (unsigned char)*s++; h = (h ^ c) * 16777619u; }
    return h;
}
static void loadCorpus() {
    char path[128]; snprintf(path, sizeof(path), "%scorpus_ru.txt", ROOT);
    FILE *f = fopen(path, "r"); if (!f) return;
    size_t n = fread(corpus, 1, sizeof(corpus)-1, f); corpus[n] = 0; fclose(f);
    char *p = corpus;
    while (*p && tokenCount < 8192) {
        while (*p && (unsigned char)*p <= 32) p++;
        if (!*p) break;
        char *start = p; while (*p && (unsigned char)*p > 32) p++;
        int len = (int)(p-start); if (len > 47) {
            len = 47;
            // Never cut a UTF-8 code point in the middle.
            while (len > 0 && (((unsigned char)start[len] & 0xC0) == 0x80)) --len;
        }
        memcpy(tokens[tokenCount], start, len); tokens[tokenCount][len] = 0;
        cleanToken(tokens[tokenCount]); if (tokens[tokenCount][0]) tokenCount++;
    }
}
static int chooseNext(int prevprev, int prev) {
    if (tokenCount < 3) return (int)(rnd() % (tokenCount ? tokenCount : 1));
    int candidates[256], count = 0;

    // Second-order chain: prefer words that followed this exact two-word context.
    if (prevprev >= 0) {
        for (int i = 0; i < tokenCount-2; ++i) {
            if (!strcmp(tokens[i], tokens[prevprev]) &&
                !strcmp(tokens[i+1], tokens[prev]) && count < 256) {
                candidates[count++] = i+2;
            }
        }
        if (count) return candidates[rnd() % count];
    }

    // Back off to a first-order transition when the pair was not observed.
    count = 0;
    for (int i = 0; i < tokenCount-1; ++i) {
        if (!strcmp(tokens[i], tokens[prev]) && count < 256) candidates[count++] = i+1;
    }
    if (count) return candidates[rnd() % count];
    return (int)(rnd() % tokenCount);
}
static void generate(char *out, int cap) {
    out[0] = 0;
    if (tokenCount < 4) { strcpy(out, "СИГНАЛ НЕ НАЙДЕН"); return; }
    int idx = rnd() % tokenCount, prevprev = -1;
    int words = 14 + (rnd() % 15);
    for (int i=0; i<words; ++i) {
        char part[56]; strncpy(part, tokens[idx], sizeof(part)-1); part[sizeof(part)-1]=0;
        if (strlen(out) + strlen(part) + 2 >= (size_t)cap) break;
        if (i) strcat(out, " ");
        strcat(out, part);
        int next = chooseNext(prevprev, idx);
        prevprev = idx;
        idx = next;
    }
    if (strlen(out)+2 < (size_t)cap) strcat(out, ".");
}
static void playWord(const char *word) {
    if (!voiceOn || audioChannel < 0 || exiting) return;
    unsigned int h = wordHash(word);
    char path[160]; snprintf(path, sizeof(path), "%svoice/w%08X.pcm", ROOT, h);
    FILE *f = fopen(path, "rb"); if (!f) return;
    short samples[2048];
    while (!feof(f) && !exiting) {
        int n = (int)fread(samples, sizeof(short), 2048, f);
        if (n <= 0) break;
        if (n < 2048) memset(samples + n, 0, (2048 - n) * sizeof(short));
        sceAudioOutputBlocking(audioChannel, PSP_AUDIO_VOLUME_MAX, samples);
        SceCtrlData pad; sceCtrlReadBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) exiting = 1;
    }
    fclose(f);
    short silence[2048]; memset(silence, 0, sizeof(silence));
    if (!exiting) sceAudioOutputBlocking(audioChannel, PSP_AUDIO_VOLUME_MAX, silence);
}
static void speak(const char *line) {
    char word[64]; int n=0;
    for (const char *p=line; ; ++p) {
        unsigned char c=(unsigned char)*p;
        if (c > 32) { if (n < 62) word[n++]=(char)c; }
        else {
            if (n) { word[n]=0; cleanToken(word); if (word[0]) playWord(word); n=0; }
            if (!c || exiting) break;
        }
    }
}
static void drawFrame(const char *line, int phase) {
    pspDebugScreenClear();
    pspDebugScreenSetTextColor(0xFF8A8A8A);
    pspDebugScreenSetXY(1, 1); pspDebugScreenPrintf("B R E D O G E N   /   DEEP SPACE VOICE");
    pspDebugScreenSetTextColor(0xFF444444);
    for (int i=0;i<7;i++) { pspDebugScreenSetXY((rnd()%64), 3+(rnd()%30)); pspDebugScreenPrintf("."); }
    if (glitchesOn && (phase%5==0)) {
        pspDebugScreenSetTextColor(0xFF7777FF);
        pspDebugScreenSetXY(0, 6+(rnd()%20)); pspDebugScreenPrintf("//// SIGNAL DESYNC ////");
    }
    pspDebugScreenSetTextColor(0xFFE0E0E0);
    pspDebugScreenSetXY(2, 12);
    int col=0, row=12;
    for (const char *p=line; *p; ++p) {
        if (glitchesOn && (rnd()%47==0)) {
            pspDebugScreenSetTextColor(0xFF5555FF);
            pspDebugScreenPrintf("%c", (rnd()%2)?'#':'?');
            pspDebugScreenSetTextColor(0xFFE0E0E0);
        } else pspDebugScreenPrintf("%c", *p);
        if (++col > 50) { col=0; row++; pspDebugScreenSetXY(2,row); }
    }
    pspDebugScreenSetTextColor(0xFF666666);
    pspDebugScreenSetXY(1, 33);
    pspDebugScreenPrintf("START: EXIT   CROSS: VOICE %s   SQUARE: GLITCH %s", voiceOn?"ON":"OFF", glitchesOn?"ON":"OFF");
    sceDisplayWaitVblankStart();
}
int main() {
    pspDebugScreenInit(); sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    seedRandom(); loadCorpus();
    audioChannel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, 2048, PSP_AUDIO_FORMAT_MONO);
    int phase=0;
    if (tokenCount < 4) { pspDebugScreenPrintf("CORPUS NOT FOUND: data/corpus_ru.txt"); sceKernelDelayThread(3000000); sceKernelExitGame(); }
    while (!exiting) {
        SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1);
        if (pad.Buttons & PSP_CTRL_START) break;
        if (pad.Buttons & PSP_CTRL_CROSS) { voiceOn=!voiceOn; sceKernelDelayThread(220000); }
        if (pad.Buttons & PSP_CTRL_SQUARE) { glitchesOn=!glitchesOn; sceKernelDelayThread(220000); }
        char line[1024]; generate(line,sizeof(line)); drawFrame(line,phase++);
        speak(line);
        sceKernelDelayThread(180000);
    }
    if (audioChannel >= 0) sceAudioChRelease(audioChannel);
    sceKernelExitGame(); return 0;
}
