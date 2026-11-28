#include <jni.h>
#include <GLES2/gl2.h>
#include <cmath>
#include <sys/uio.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int screenW, screenH;

// ============================================================
// الأوفستات اللي جبتها (الإصدار 1.132.1)
// ============================================================
#define OFFSET_VIEW_MATRIX 0x19532CC
#define OFFSET_ENTITY_LIST 0x1934D80
#define OFFSET_PLAYER_IS_ALIVE 0x110
#define OFFSET_POS_X 0x068
#define OFFSET_POS_Y 0x06C
#define OFFSET_POS_Z 0x070

struct Vector3 { float X, Y, Z; };
struct Vector2 { float X, Y; };

bool read_mem(int pid, uintptr_t address, void* buffer, size_t size) {
    struct iovec local = { buffer, size };
    struct iovec remote = { (void*)address, size };
    return process_vm_readv(pid, &local, 1, &remote, 1, 0) == size;
}

template<typename T> T Read(int pid, uintptr_t addr) {
    T val; read_mem(pid, addr, &val, sizeof(T)); return val;
}

uintptr_t get_module_base(int pid, const char* module_name) {
    char filename[64];
    snprintf(filename, sizeof(filename), "/proc/%d/maps", pid);
    FILE* fp = fopen(filename, "r");
    if (!fp) return 0;
    char line[512];
    uintptr_t base = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, module_name)) {
            sscanf(line, "%lx-%*lx", &base);
            break;
        }
    }
    fclose(fp);
    return base;
}

bool WorldToScreen(Vector3 pos, Vector2& screen, float* matrix, int width, int height) {
    float clipX = pos.X * matrix[0] + pos.Y * matrix[4] + pos.Z * matrix[8] + matrix[12];
    float clipY = pos.X * matrix[1] + pos.Y * matrix[5] + pos.Z * matrix[9] + matrix[13];
    float clipW = pos.X * matrix[3] + pos.Y * matrix[7] + pos.Z * matrix[11] + matrix[15];

    if (clipW < 0.1f) return false;

    float ndcX = clipX / clipW;
    float ndcY = clipY / clipW;
    screen.X = (width / 2.0f) * (ndcX + 1.0f);
    screen.Y = (height / 2.0f) * (1.0f - ndcY);
    return true;
}

void DrawBox(float x, float y, float w, float h, float r, float g, float b) {
    GLfloat vertices[] = { x, y, 0, x+w, y, 0, x+w, y+h, 0, x, y+h, 0 };
    glLineWidth(2.0f);
    glColor4f(r, g, b, 1.0f);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, vertices);
    glDrawArrays(GL_LINE_LOOP, 0, 4);
}

void DrawLine(float x1, float y1, float x2, float y2, float r, float g, float b) {
    GLfloat vertices[] = { x1, y1, 0, x2, y2, 0 };
    glLineWidth(2.0f);
    glColor4f(r, g, b, 1.0f);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, vertices);
    glDrawArrays(GL_LINES, 0, 2);
}

extern "C" JNIEXPORT void JNICALL
Java_com_ff_esp_ESPOverlay_nativeInit(JNIEnv *env, jobject thiz, jint width, jint height) {
    screenW = width; screenH = height;
}

extern "C" JNIEXPORT void JNICALL
Java_com_ff_esp_ESPOverlay_nativeRender(JNIEnv *env, jobject thiz) {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    FILE* fp = popen("pidof com.dts.freefireth", "r");
    char pid_str[16] = {0};
    if (fp) { fgets(pid_str, sizeof(pid_str), fp); pclose(fp); }
    int pid = atoi(pid_str);
    if (pid <= 0) return;

    uintptr_t base = get_module_base(pid, "libil2cpp.so");
    if (!base) return;

    float viewMatrix[16];
    read_mem(pid, base + OFFSET_VIEW_MATRIX, viewMatrix, sizeof(viewMatrix));

    uintptr_t entityList = Read<uintptr_t>(pid, base + OFFSET_ENTITY_LIST);
    
    if (entityList) {
        for (int i = 0; i < 50; i++) {
            uintptr_t entity = Read<uintptr_t>(pid, entityList + (i * 8));
            if (!entity) continue;

            bool isAlive = Read<bool>(pid, entity + OFFSET_PLAYER_IS_ALIVE);
            if (!isAlive) continue;

            Vector3 pos;
            pos.X = Read<float>(pid, entity + OFFSET_POS_X);
            pos.Y = Read<float>(pid, entity + OFFSET_POS_Y);
            pos.Z = Read<float>(pid, entity + OFFSET_POS_Z);

            Vector3 head = pos; head.Y += 1.8f; // تقدير لموقع الرأس

            Vector2 screenPos, headScreen;
            if (WorldToScreen(pos, screenPos, viewMatrix, screenW, screenH) &&
                WorldToScreen(head, headScreen, viewMatrix, screenW, screenH)) {
                
                float boxH = screenPos.Y - headScreen.Y;
                float boxW = boxH / 2.0f;

                // رسم المربع (ESP Box)
                DrawBox(headScreen.X - (boxW/2), headScreen.Y, boxW, boxH, 1.0f, 0.0f, 0.0f);
                // رسم خط (ESP Line)
                DrawLine(screenW/2, screenH, screenPos.X, screenPos.Y, 0.0f, 1.0f, 0.0f);
            }
        }
    }
}
