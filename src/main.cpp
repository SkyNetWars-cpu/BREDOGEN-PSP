#include <pspkernel.h>
#include <pspdebug.h>
#include <pspge.h>
#include "font_ru.h"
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

static unsigned int rnd();
static unsigned int *framebuffer = 0;
static unsigned int *frontBuffer = 0;
static const int FB_STRIDE = 512;
static const int SCREEN_W = 480;
static const int SCREEN_H = 272;
static void initRenderer() {
    // The LCD/GE reads physical eDRAM; use its uncached KSEG1 alias for CPU writes.
    // PSPSDK's own pspDebugScreenInitEx() applies the same 0x40000000 alias.
    sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, SCREEN_W, SCREEN_H);
    frontBuffer = (unsigned int *)((unsigned int)sceGeEdramGetAddr() | 0x40000000u);
    framebuffer = frontBuffer + FB_STRIDE * SCREEN_H;
    sceDisplayWaitVblankStart();
    sceDisplaySetFrameBuf(frontBuffer, FB_STRIDE, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTVSYNC);
}
static void putPixel(int x, int y, unsigned int color) {
    if (framebuffer && x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H)
        framebuffer[y * FB_STRIDE + x] = color;
}
static unsigned int readCodepoint(const unsigned char **p) {
    const unsigned char *s = *p;
    if (s[0] < 0x80) { *p = s + 1; return s[0]; }
    if ((s[0] & 0xE0) == 0xC0 && s[1]) {
        unsigned int cp=((s[0]&31)<<6)|(s[1]&63); *p=s+2; return cp;
    }
    if ((s[0] & 0xF0) == 0xE0 && s[1] && s[2]) {
        unsigned int cp=((s[0]&15)<<12)|((s[1]&63)<<6)|(s[2]&63); *p=s+3; return cp;
    }
    *p=s+1; return '?';
}
static void drawGlyph(int x, int y, unsigned int cp, unsigned int color, int scale) {
    int yo = (cp == 0x401 || cp == 0x451);
    if (cp >= 0x430 && cp <= 0x44F) cp -= 0x20;
    if (yo) cp = 0x415;
    if (cp >= 0x410 && cp <= 0x42F) {
        int index=(int)(cp-0x410);
        for(int row=0;row<7;++row) for(int col=0;col<5;++col)
            if(FONT_RU[index][row]&(1<<(4-col)))
                for(int sy=0;sy<scale;++sy) for(int sx=0;sx<scale;++sx)
                    putPixel(x+col*scale+sx,y+row*scale+sy,color);
        if (yo) {
            putPixel(x+scale,y-2*scale,color); putPixel(x+3*scale,y-2*scale,color);
        }
        return;
    }
    if (cp==' ' ) return;
    if (cp=='.' || cp==',' || cp==':' || cp==';' || cp=='!') {
        putPixel(x+2*scale,y+6*scale,color);
        if(cp==',') putPixel(x+scale,y+7*scale,color);
        if(cp==':' || cp==';') putPixel(x+2*scale,y+2*scale,color);
        if(cp==';') putPixel(x+scale,y+7*scale,color);
        if(cp=='!') for(int k=0;k<5*scale;++k) putPixel(x+2*scale,y+k,color);
        return;
    }
    if (cp=='?' ) {
        const unsigned char q[7]={14,17,1,2,4,0,4};
        for(int row=0;row<7;++row) for(int col=0;col<5;++col)
            if(q[row]&(1<<(4-col))) for(int sy=0;sy<scale;++sy) for(int sx=0;sx<scale;++sx)
                putPixel(x+col*scale+sx,y+row*scale+sy,color);
        return;
    }
    if (cp=='-' || cp==0x2014)
        for(int col=0;col<5;++col) for(int sx=0;sx<scale;++sx) putPixel(x+col*scale+sx,y+3*scale,color);
}
static int drawText(const char *str, int x, int y, int maxY, unsigned int color, int scale, int glitch) {
    const unsigned char *p=(const unsigned char*)str;
    int startX=x, advance=6*scale, lineHeight=9*scale;
    while(*p && y+7*scale<maxY) {
        unsigned int cp=readCodepoint(&p);
        if(cp=='\n') { x=startX; y+=lineHeight; continue; }
        if(x+5*scale>=SCREEN_W-12) { x=startX; y+=lineHeight; }
        if(y+7*scale>=maxY) break;
        if(glitch && rnd()%71==0 && cp!=' ') drawGlyph(x,y,'?',color,scale);
        else drawGlyph(x,y,cp,color,scale);
        x+=advance;
    }
    return y;
}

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
    if (!framebuffer) initRenderer();
    for (int i=0;i<FB_STRIDE*SCREEN_H;++i) framebuffer[i]=0xFF03040A;
    for (int y=0;y<SCREEN_H;y+=4) for (int x=0;x<SCREEN_W;x+=8) putPixel(x,y,0xFF080A12);
    for (int i=0;i<18;++i) putPixel(rnd()%SCREEN_W,rnd()%SCREEN_H,(rnd()%3)?0xFF303443:0xFF606A82);
    drawText("БРЕДОГЕН / ГОЛОС КОСМОСА",18,18,48,0xFF8A9BB8,2,0);
    if(glitchesOn && phase%5==0) {
        drawText("СИГНАЛ СБОЙ",18,58,82,0xFF7777FF,2,0);
        for(int i=0;i<24;++i) putPixel(rnd()%SCREEN_W,88+rnd()%110,0xFF5555FF);
    }
    drawText(line,18,100,224,0xFFE0E5EF,2,glitchesOn);
    char status[128];
    snprintf(status,sizeof(status),"СТАРТ ВЫХОД КРЕСТ ГОЛОС %s КВАДРАТ %s",
             voiceOn?"ВКЛ":"ВЫКЛ",glitchesOn?"ВКЛ":"ВЫКЛ");
    drawText(status,18,242,270,0xFF777F91,1,0);
    // framebuffer is in the uncached eDRAM alias, so no data-cache writeback is needed.
    sceDisplayWaitVblankStart();
    sceDisplaySetFrameBuf(framebuffer, FB_STRIDE, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTVSYNC);
    unsigned int *oldFront = frontBuffer;
    frontBuffer = framebuffer;
    framebuffer = oldFront;
}
int main() {
    // Diagnostic renderer: use the PSPSDK's proven debug framebuffer path.
    // This deliberately bypasses our custom double-buffer code until startup is verified.
    pspDebugScreenInit();
    pspDebugScreenSetBackColor(0xFF03040A);
    pspDebugScreenSetTextColor(0xFFE0E5EF);
    pspDebugScreenClear();
    pspDebugScreenPrintf("BREDOGEN / PSP STARTUP TEST\\n");
    pspDebugScreenPrintf("==========================\\n");
    pspDebugScreenPrintf("DISPLAY: PSPSDK DEBUG SCREEN OK\\n");

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    seedRandom();

    pspDebugScreenPrintf("CORPUS: loading...\\n");
    loadCorpus();
    pspDebugScreenPrintf("CORPUS TOKENS: %d\\n", tokenCount);

    audioChannel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, 2048, PSP_AUDIO_FORMAT_MONO);
    pspDebugScreenPrintf("AUDIO CHANNEL: %d\\n", audioChannel);

    if (tokenCount < 4) {
        pspDebugScreenPrintf("\\nERROR: corpus missing or unreadable.\\n");
        pspDebugScreenPrintf("Expected: ms0:/PSP/GAME/BREDOGEN/data/corpus_ru.txt\\n");
        sceKernelDelayThread(10000000);
        sceKernelExitGame();
        return 0;
    }

    pspDebugScreenPrintf("MARKOV: ready\\n");
    pspDebugScreenPrintf("VOICE: %s\\n", audioChannel >= 0 ? "ready" : "unavailable");
    pspDebugScreenPrintf("\\nSTART = exit | CROSS = voice | SQUARE = glitches\\n");

    int phase = 0;
    while (!exiting) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;
        if (pad.Buttons & PSP_CTRL_CROSS) {
            voiceOn = !voiceOn;
            sceKernelDelayThread(220000);
        }
        if (pad.Buttons & PSP_CTRL_SQUARE) {
            glitchesOn = !glitchesOn;
            sceKernelDelayThread(220000);
        }

        char line[1024];
        generate(line, sizeof(line));
        pspDebugScreenClear();
        pspDebugScreenPrintf("BREDOGEN / STARTUP TEST\\n");
        pspDebugScreenPrintf("DISPLAY: PSPSDK\\n");
        pspDebugScreenPrintf("TOKENS: %d | PHRASE: %d BYTES\\n", tokenCount, (int)strlen(line));
        pspDebugScreenPrintf("VOICE: %s | GLITCH: %s\\n\\n",
                             voiceOn ? "ON" : "OFF", glitchesOn ? "ON" : "OFF");
        pspDebugScreenPrintf("TEXT GENERATED. AUDIO PLAYBACK FOLLOWS.\\n");
        pspDebugScreenPrintf("If this screen stays visible, startup and\\n");
        pspDebugScreenPrintf("the standard display path are working.\\n");
        speak(line);
        ++phase;
        sceKernelDelayThread(180000);
    }

    if (audioChannel >= 0) sceAudioChRelease(audioChannel);
    sceKernelExitGame();
    return 0;
}
