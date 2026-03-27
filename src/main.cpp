#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <windows.h>
#include <math.h>
#include <vector>
#include <algorithm>
#include "sensor_state.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Constants
#define UDP_PORT 5005
#define BUFFER_SIZE 1024
#define PI 3.1415926535f
#define WHEEL_DIAMETER_MM 600.0f
#define GEAR_RATIO 9.0f

// Neo Colors
#define NEO_CYAN IM_COL32(0, 180, 200, 255)
#define NEO_WHITE IM_COL32(40, 40, 45, 255)  // Adjusted for Light Mode
#define NEO_GREY IM_COL32(100, 100, 110, 200)
#define NEO_GREEN IM_COL32(40, 180, 80, 255)
#define NEO_RED IM_COL32(220, 40, 40, 255)
#define NEO_ORANGE IM_COL32(240, 120, 0, 255)
#define NEO_BLUE IM_COL32(60, 100, 240, 255)
#define HUD_BG_COLOR ImVec4(0.94f, 0.94f, 0.96f, 1.0f)

// Globals
SensorState g_sensor_state;
CRITICAL_SECTION g_sensor_lock;
std::vector<float> g_temp_history(120, 0.0f);
int g_temp_ptr = 0;

// Fonts
ImFont* font_large = nullptr;
ImFont* font_standard = nullptr;

struct Texture {
    GLuint id;
    int width, height;
    float aspect;
};
Texture g_textures[5];

struct DisplayState {
    float rpm = 0;
    float temp = 0;
    float battery = 0;
    float speed = 0;
    float power_usage = 0; // -100 to 100
    float motor_load = 0;  // 0 to 100
    float pulse = 0;
} g_display;

float lerp(float a, float b, float f) { return a + f * (b - a); }

void parse_message(const char* msg) {
    EnterCriticalSection(&g_sensor_lock);
    if (strncmp(msg, "RPM:", 4) == 0) g_sensor_state.rpm = (float)atof(msg + 4);
    else if (strncmp(msg, "TEMP:", 5) == 0) {
        g_sensor_state.temperature = (float)atof(msg + 5);
        g_temp_history[g_temp_ptr] = g_sensor_state.temperature;
        g_temp_ptr = (g_temp_ptr + 1) % 120;
    } else if (strncmp(msg, "BATTERY:", 8) == 0) {
        char buffer[256]; strncpy(buffer, msg + 8, 255);
        char* token = strtok(buffer, ":");
        if (token) {
            g_sensor_state.battery_percent = (float)atof(token);
            token = strtok(NULL, ":");
            if (token) g_sensor_state.is_charging = (strcmp(token, "CHARGING") == 0);
        }
    } else if (strncmp(msg, "DOORS:", 6) == 0) g_sensor_state.door_mask = (uint8_t)strtol(msg + 6, NULL, 2);
    else if (strncmp(msg, "GEAR:", 5) == 0) g_sensor_state.gear = msg[5];
    else if (strncmp(msg, "AI:", 3) == 0) strncpy(g_sensor_state.ai_text, msg + 3, 255);
    else if (strncmp(msg, "HEADLIGHTS:", 11) == 0) {
        const char* val = msg + 11;
        if (strcmp(val, "OFF") == 0) { g_sensor_state.headlight_state = 0; g_sensor_state.turn_signal_state = 0; }
        else if (strcmp(val, "BOTH") == 0) g_sensor_state.headlight_state = 1;
        else if (strcmp(val, "ALERT") == 0) g_sensor_state.headlight_state = 2;
        else if (strcmp(val, "LEFT") == 0) g_sensor_state.turn_signal_state = 1;
        else if (strcmp(val, "RIGHT") == 0) g_sensor_state.turn_signal_state = 2;
    }
    LeaveCriticalSection(&g_sensor_lock);
}

DWORD WINAPI receiver_thread(LPVOID arg) {
    WSADATA wsa; SOCKET s; struct sockaddr_in server, si_other; int slen = sizeof(si_other); char buf[BUFFER_SIZE];
    WSAStartup(MAKEWORD(2, 2), &wsa);
    s = socket(AF_INET, SOCK_DGRAM, 0);
    server.sin_family = AF_INET; server.sin_addr.s_addr = INADDR_ANY; server.sin_port = htons(UDP_PORT);
    bind(s, (struct sockaddr*)&server, sizeof(server));
    while (1) {
        memset(buf, 0, BUFFER_SIZE);
        if (recvfrom(s, buf, BUFFER_SIZE, 0, (struct sockaddr*)&si_other, &slen) == SOCKET_ERROR) break;
        parse_message(buf);
    }
    return 0;
}

Texture load_texture(const char* path) {
    Texture t = {0, 0, 0, 0.0f}; int ch;
    unsigned char* d = stbi_load(path, &t.width, &t.height, &ch, 4);
    if (!d) return t;
    glGenTextures(1, &t.id); glBindTexture(GL_TEXTURE_2D, t.id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t.width, t.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, d);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(d); t.aspect = (float)t.width / (float)t.height;
    return t;
}

int main() {
    InitializeCriticalSection(&g_sensor_lock);
    CreateThread(NULL, 0, receiver_thread, NULL, 0, NULL);
    glfwInit();
    GLFWwindow* window = glfwCreateWindow(1280, 720, "EV HUD 2026", NULL, NULL);
    glfwMakeContextCurrent(window); glfwSwapInterval(1);
    glewInit();
    
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // FONT SETUP
    font_large = io.Fonts->AddFontFromFileTTF("fonts/Orbitron-Regular.ttf", 48.0f);
    font_standard = io.Fonts->AddFontFromFileTTF("fonts/Orbitron-Regular.ttf", 20.0f);
    if (!font_large) font_large = io.Fonts->AddFontDefault();
    if (!font_standard) font_standard = io.Fonts->AddFontDefault();

    g_textures[0] = load_texture("assets/0000.png");
    for(int i=1; i<5; i++) { char p[32]; sprintf(p, "assets/%04d.png", (int)pow(10, 4-i)); g_textures[i] = load_texture(p); }

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        float dt = 1.0f/60.0f;
        g_display.pulse = (float)sin(glfwGetTime() * 3.0) * 0.5f + 0.5f;

        ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame();
        SensorState s; EnterCriticalSection(&g_sensor_lock); s = g_sensor_state; LeaveCriticalSection(&g_sensor_lock);

        float lf = std::min(dt * 8.0f, 1.0f);
        g_display.rpm = lerp(g_display.rpm, s.rpm, lf);
        g_display.temp = lerp(g_display.temp, s.temperature, lf);
        g_display.battery = lerp(g_display.battery, s.battery_percent, lf);
        
        float target_speed = (s.rpm * PI * WHEEL_DIAMETER_MM * 60.0f) / (GEAR_RATIO * 1000000.0f);
        g_display.speed = lerp(g_display.speed, target_speed, lf);
        
        // Simulation Logic for Power & Load
        float target_power = (target_speed - g_display.speed) * 10.0f;
        target_power = std::clamp(target_power, -100.0f, 100.0f);
        g_display.power_usage = lerp(g_display.power_usage, target_power, lf);
        
        float target_load = (s.rpm / 8000.0f) * 100.0f;
        g_display.motor_load = lerp(g_display.motor_load, target_load, lf);

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("HUD", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoInputs);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        
        ImVec2 sz = io.DisplaySize;
        ImVec2 c_left = ImVec2(sz.x * 0.18f, sz.y * 0.5f);
        ImVec2 c_center = ImVec2(sz.x * 0.50f, sz.y * 0.5f);
        ImVec2 c_right = ImVec2(sz.x * 0.82f, sz.y * 0.5f);

        static float door_view_alpha = 0.0f;
        door_view_alpha = lerp(door_view_alpha, (s.door_mask != 0 ? 1.0f : 0.0f), lf);

        // --- TOP UI: TURN SIGNALS & HEADLIGHTS ---
        float icon_y = 40.0f;
        float arrow_size = 25.0f;
        ImU32 signal_on_col = NEO_ORANGE;
        ImU32 signal_off_col = IM_COL32(200, 200, 210, 100);

        // Left Arrow
        ImVec2 la = ImVec2(sz.x * 0.42f, icon_y + 10);
        bool left_active = (s.turn_signal_state == 1 && g_display.pulse > 0.5f);
        dl->AddTriangleFilled(ImVec2(la.x - arrow_size, la.y), ImVec2(la.x, la.y - arrow_size*0.6f), ImVec2(la.x, la.y + arrow_size*0.6f), left_active ? signal_on_col : signal_off_col);
        dl->AddRectFilled(ImVec2(la.x, la.y - arrow_size*0.3f), ImVec2(la.x + arrow_size, la.y + arrow_size*0.3f), left_active ? signal_on_col : signal_off_col);

        // Right Arrow
        ImVec2 ra = ImVec2(sz.x * 0.58f, icon_y + 10);
        bool right_active = (s.turn_signal_state == 2 && g_display.pulse > 0.5f);
        dl->AddTriangleFilled(ImVec2(ra.x + arrow_size, ra.y), ImVec2(ra.x, ra.y - arrow_size*0.6f), ImVec2(ra.x, ra.y + arrow_size*0.6f), right_active ? signal_on_col : signal_off_col);
        dl->AddRectFilled(ImVec2(ra.x - arrow_size, ra.y - arrow_size*0.3f), ImVec2(ra.x, ra.y + arrow_size*0.3f), right_active ? signal_on_col : signal_off_col);

        // Headlight Status Icon
        ImVec2 hp = ImVec2(sz.x - 200, icon_y);
        if (s.headlight_state == 1) { // ON
            dl->AddCircle(ImVec2(hp.x + 10, hp.y + 12), 10.0f, NEO_CYAN, 20, 2.5f);
            for(int i=-1; i<=1; i++) dl->AddLine(ImVec2(hp.x - 12, hp.y + 12 + i*6), ImVec2(hp.x - 2, hp.y + 12 + i*6), NEO_CYAN, 2.0f);
        } else if (s.headlight_state == 2) { // ALERT
            ImU32 alert_blink = (g_display.pulse > 0.5f) ? NEO_RED : IM_COL32(180, 0, 0, 255);
            ImVec2 tp[3] = { ImVec2(hp.x + 10, hp.y), ImVec2(hp.x - 10, hp.y + 25), ImVec2(hp.x + 30, hp.y + 25) };
            dl->AddTriangleFilled(tp[0], tp[1], tp[2], alert_blink);
            dl->AddText(font_standard, 20.0f, ImVec2(hp.x + 6, hp.y + 4), IM_COL32(255, 255, 255, 255), "!");
        }

        // --- DOOR SYSTEM OVERLAY ---
        if (door_view_alpha > 0.01f) {
            float scale = 0.4f * door_view_alpha;
            ImVec2 img_sz = ImVec2(g_textures[0].width * scale, g_textures[0].height * scale);
            ImVec2 img_pos = ImVec2(c_center.x - img_sz.x * 0.5f, c_center.y - img_sz.y * 0.5f);
            ImU32 door_tint = IM_COL32(255, 255, 255, (int)(255 * door_view_alpha));
            dl->AddImage((ImTextureID)(intptr_t)g_textures[0].id, img_pos, ImVec2(img_pos.x + img_sz.x, img_pos.y + img_sz.y), ImVec2(0,0), ImVec2(1,1), door_tint);
            for(int i=1; i<5; i++) if (s.door_mask & (1 << (4-i))) dl->AddImage((ImTextureID)(intptr_t)g_textures[i].id, img_pos, ImVec2(img_pos.x + img_sz.x, img_pos.y + img_sz.y), ImVec2(0,0), ImVec2(1,1), door_tint);
        }

        // --- CENTER GAUGE: SPEED ---
        float speed_limit = 260.0f;
        float speed_val = std::clamp(g_display.speed, 0.0f, speed_limit);
        float center_alpha = 1.0f - door_view_alpha;
        if (center_alpha > 0.01f) {
            ImU32 c_col = IM_COL32(180, 180, 190, (int)(60 * center_alpha));
            ImU32 s_col = IM_COL32((NEO_CYAN >> 0) & 0xFF, (NEO_CYAN >> 8) & 0xFF, (NEO_CYAN >> 16) & 0xFF, (int)(255 * center_alpha));
            dl->AddCircle(c_center, 180.0f, c_col, 100, 5.0f);
            dl->PathArcTo(c_center, 180.0f, PI * 0.75f, PI * 0.75f + (PI * 1.5f) * (speed_val / speed_limit), 100); dl->PathStroke(s_col, 0, 10.0f);
            char speed_txt[16]; sprintf(speed_txt, "%d", (int)speed_val);
            ImGui::PushFont(font_large);
            ImVec2 ts = ImGui::CalcTextSize(speed_txt);
            dl->AddText(ImVec2(c_center.x - ts.x*0.5f, c_center.y - ts.y*0.5f), IM_COL32(40, 40, 45, (int)(255 * center_alpha)), speed_txt);
            ImGui::PopFont();
            ImGui::PushFont(font_standard);
            dl->AddText(ImVec2(c_center.x - 20, c_center.y + 40), IM_COL32(100, 100, 110, (int)(200 * center_alpha)), "KM/H");
            ImGui::PopFont();
        }
        
        // Gears
        ImGui::PushFont(font_standard);
        const char* gs[] = {"P", "R", "N", "D"};
        float gx = c_center.x - 90;
        for(int i=0; i<4; i++) {
            bool active = (s.gear == gs[i][0]);
            ImU32 g_col = active ? NEO_CYAN : IM_COL32(180, 180, 190, 255);
            dl->AddText(ImVec2(gx, c_center.y + 120 + 40 * door_view_alpha), g_col, gs[i]);
            if(active) dl->AddRect(ImVec2(gx-5, c_center.y + 115 + 40 * door_view_alpha), ImVec2(gx+25, c_center.y + 145 + 40 * door_view_alpha), NEO_CYAN, 4.0f);
            gx += 50;
        }
        ImGui::PopFont();

        float peri_scale = 1.0f - 0.2f * door_view_alpha;
        float peri_r = 130.0f * peri_scale;

        // --- LEFT GAUGE: RPM (Blue) ---
        dl->AddCircle(c_left, peri_r, IM_COL32(180, 180, 190, 60), 80, 3.0f);
        dl->PathArcTo(c_left, peri_r, PI * 0.75f, PI * 0.75f + (PI * 1.5f) * (g_display.rpm / 8000.0f), 50); dl->PathStroke(NEO_BLUE, 0, 8.0f * peri_scale);
        char rpm_val_txt[16]; sprintf(rpm_val_txt, "%d", (int)g_display.rpm);
        ImGui::PushFont(font_standard);
        ImVec2 rpm_sz = ImGui::CalcTextSize(rpm_val_txt);
        dl->AddText(ImVec2(c_left.x - rpm_sz.x*0.5f, c_left.y - rpm_sz.y*0.5f), NEO_WHITE, rpm_val_txt);
        dl->AddText(ImVec2(c_left.x - 25 * peri_scale, c_left.y + 140 * peri_scale), NEO_GREY, "RPM");
        ImGui::PopFont();

        // --- RIGHT GAUGE: ENDURANCE (Orange) ---
        dl->AddCircle(c_right, peri_r, IM_COL32(180, 180, 190, 60), 80, 3.0f);
        dl->PathArcTo(c_right, peri_r, PI * 1.5f, PI * 1.5f + (PI * 2.0f) * (g_display.battery / 100.0f), 100); dl->PathStroke(NEO_ORANGE, 0, 8.0f * peri_scale);
        float th = s.battery_percent * 0.24f;
        char timer_txt[32]; sprintf(timer_txt, "%02dh %02dm", (int)th, (int)((th - (int)th) * 60));
        ImGui::PushFont(font_standard);
        ImVec2 timer_sz = ImGui::CalcTextSize(timer_txt);
        dl->AddText(ImVec2(c_right.x - timer_sz.x * 0.5f, c_right.y - timer_sz.y * 0.5f), NEO_WHITE, timer_txt);
        dl->AddText(ImVec2(c_right.x - 45 * peri_scale, c_right.y + 40 * peri_scale), NEO_GREY, "EST. RANGE");
        ImGui::PopFont();

        // --- TOP UI ---
        ImVec2 bp = ImVec2(sz.x - 120, 40);
        dl->AddRect(bp, ImVec2(bp.x+60, bp.y+25), NEO_WHITE, 6.0f, 0, 2.0f);
        dl->AddRectFilled(ImVec2(bp.x+62, bp.y+7), ImVec2(bp.x+65, bp.y+18), NEO_WHITE, 2.0f);
        ImU32 bc = (g_display.battery < 20) ? NEO_RED : (g_display.battery < 50 ? NEO_ORANGE : NEO_GREEN);
        dl->AddRectFilled(ImVec2(bp.x+3, bp.y+3), ImVec2(bp.x+3 + 54*(g_display.battery/100.0f), bp.y+22), bc, 3.0f);
        if (s.is_charging && g_display.pulse > 0.3f) {
            ImVec2 lp = ImVec2(bp.x + 25, bp.y + 12);
            dl->AddLine(ImVec2(lp.x + 3, lp.y - 8), ImVec2(lp.x - 3, lp.y + 2), IM_COL32(255, 255, 255, 255), 2.0f);
            dl->AddLine(ImVec2(lp.x - 3, lp.y + 2), ImVec2(lp.x + 3, lp.y - 2), IM_COL32(255, 255, 255, 255), 2.0f);
            dl->AddLine(ImVec2(lp.x + 3, lp.y - 2), ImVec2(lp.x - 3, lp.y + 8), IM_COL32(255, 255, 255, 255), 2.0f);
        }
        ImGui::PushFont(font_standard);
        char thermal_txt[32]; sprintf(thermal_txt, "SYS TEMP: %.1f C", g_display.temp);
        dl->AddText(ImVec2(40, 40), NEO_WHITE, thermal_txt);
        ImGui::PopFont();

        // AI
        ImVec2 ap = ImVec2(60, sz.y - 80);
        dl->AddCircle(ap, 20.0f, NEO_RED, 32, 2.0f);
        dl->AddLine(ImVec2(ap.x, ap.y - 10), ImVec2(ap.x, ap.y + 2), NEO_RED, 3.0f);
        dl->AddCircleFilled(ImVec2(ap.x, ap.y + 8), 2.5f, NEO_RED);
        ImGui::PushFont(font_standard);
        dl->AddText(ImVec2(ap.x + 40, ap.y - 10), NEO_WHITE, s.ai_text);
        ImGui::PopFont();

        ImGui::End();
        ImGui::Render();
        glViewport(0, 0, (int)sz.x, (int)sz.y);
        glClearColor(HUD_BG_COLOR.x, HUD_BG_COLOR.y, HUD_BG_COLOR.z, HUD_BG_COLOR.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }
    return 0;
}
