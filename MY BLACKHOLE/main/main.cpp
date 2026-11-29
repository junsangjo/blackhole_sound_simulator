#include <algorithm>
#include "blackhole_set.cpp"
#include "raylib.h"
using namespace std;

int main() {
    const int W = 1000, H = 560;
    InitWindow(W, H, "Black hole fall simulator");
    InitAudioDevice();                                  // 소리 장치 켜기
    SetTargetFPS(60);

    // 블랙홀을 그리는 셰이더 불러오기 (randering 폴더의 blackhole.fs)
    Shader bh_shader = LoadShader(0, TextFormat("%s../randering/blackhole.fs", GetApplicationDirectory()));
    int loc_res  = GetShaderLocation(bh_shader, "uRes");    // 셰이더 안의 변수 위치 찾기
    int loc_r    = GetShaderLocation(bh_shader, "uR");
    int loc_el   = GetShaderLocation(bh_shader, "uEl");
    int loc_time = GetShaderLocation(bh_shader, "uTime");
    int loc_yaw  = GetShaderLocation(bh_shader, "uYaw");
    int loc_phi  = GetShaderLocation(bh_shader, "uPhi");

    // 소리 파일 불러오기 (실행 파일이 있는 main 폴더 기준으로 ../audio/blackhole.wav)
    Music sound = LoadMusicStream(TextFormat("%s../audio/YangDall_Lie.mp3", GetApplicationDirectory()));
    sound.looping = true;
    Font font = LoadFontEx(TextFormat("%s../font/Montserrat/static/Montserrat-Light.ttf", GetApplicationDirectory()), 64, 0, 0);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);   // 글자 가장자리를 부드럽게
    //여기까지 화면출력 준비
    
    const double mass  = 7.8;   // 블랙홀 질량
    const double start = 8.0;    // 시작 거리 (r_s 의 배수)
    const double L        = 1.2;     // 각운동량. 0이면 곧장 낙하, 1.85 이하만 지평선에 닿음
    const double duration = 28.0;    // 재생 시간(초)

    schwarzschild_blackhole bh(mass);
    double rs_km  = bh.event_horizon() / fixed::Km;   // r_s (km)

    // 지평선까지 걸리는 시간은 미리 한 번 돌려서 구함 (r_s/c 단위)
    falling astro(start, L);
    while (!astro.at_horizon() && astro.tau() < 400.0) astro.step(0.001);
    double fall_time = astro.tau();
    double speed     = fall_time / duration;          // 1초 재생에 흘러야 할 시간 (r_s/c 단위)

    falling start_(start, L);
    bool playing = false;
    bool started = false;   // 소리를 한 번이라도 시작했는지

    while (!WindowShouldClose()) {
        // ---------- 입력 ----------
        if (IsKeyPressed(KEY_SPACE)) {
            playing = !playing;
            if (!started) { PlayMusicStream(sound); started = true; }
            else if (playing) ResumeMusicStream(sound);
            else PauseMusicStream(sound);
        }
        if (IsKeyPressed(KEY_R)) { start_ = falling(start, L); playing = false; StopMusicStream(sound); started = false; }

        // ---------- 갱신 ----------
        if (playing) {
            double left = speed * GetFrameTime();   // 이번 프레임에 흘러야 할 시간
            while (left > 0 && !start_.at_horizon()) {
                double h = std::min(0.001, left);
                start_.step(h);
                left -= h;
            }
            if (start_.at_horizon()) { playing = false; StopMusicStream(sound); }
        }

        // ---------- 소리: 재생 속도 = 시간 지연율 ----------
        if (started) {
            UpdateMusicStream(sound);                                          // 소리를 계속 공급 (매 프레임 필요)
            SetMusicPitch(sound, (float)std::max(0.01, start_.rate()));          // 노래 속도 = 시간 지연율 (0.01은 소리 장치가 0을 못 받아서 둔 최소값)
        }

        // ---------- 그리기 ----------
        BeginDrawing();
        ClearBackground(BLACK);

        // 블랙홀 그리기: 셰이더에 값을 넘기고, 화면 전체를 셰이더로 칠한다
        float res[2]  = { (float)GetRenderWidth(), (float)GetRenderHeight() };
        float cam_r   = (float)start_.r();                  // 우주선의 거리 (r_s 의 배수)
        float elev    = 7.0f * DEG2RAD;                   // 시선 높이각 (7도)
        float t_now   = (float)GetTime();
        // 가는 방향을 바라본다: 안쪽으로 가는 속도와 옆으로 도는 속도의 비율이 시선의 각도
        // (L이 0이면 0도라서 블랙홀 중심을 그대로 본다)
        const float look = 1.0f;   // 0이면 항상 블랙홀 중심, 1이면 가는 방향
        float yaw     = (float)(-look * std::atan2(L / start_.r(), std::max(-start_.v(), 1e-9)));
        float phi     = (float)start_.phi();               // 블랙홀 둘레를 돈 각도

        SetShaderValue(bh_shader, loc_res,  res,     SHADER_UNIFORM_VEC2);
        SetShaderValue(bh_shader, loc_r,    &cam_r,  SHADER_UNIFORM_FLOAT);
        SetShaderValue(bh_shader, loc_el,   &elev,   SHADER_UNIFORM_FLOAT);
        SetShaderValue(bh_shader, loc_time, &t_now,  SHADER_UNIFORM_FLOAT);
        SetShaderValue(bh_shader, loc_yaw,  &yaw,    SHADER_UNIFORM_FLOAT);
        SetShaderValue(bh_shader, loc_phi,  &phi,    SHADER_UNIFORM_FLOAT);
        BeginShaderMode(bh_shader);
        DrawRectangle(0, 0, W, H, WHITE);
        EndShaderMode();

        // 우측 상단: 시간 지연 표시. 위에서부터 글자 크기만큼 내려가며 쌓는다
        float y = 22;                                   // 첫 줄의 위쪽 위치
        auto right_line = [&](const char* text, float size, Color color, float gap) {
            Vector2 w = MeasureTextEx(font, text, size, 1);
            DrawTextEx(font, text, Vector2{ W - 24 - w.x, y }, size, 1, color);
            y += size + gap;                            // 다음 줄은 이 줄 크기 + 간격만큼 아래
        };
        right_line("time dilation 1Sec", 20, Fade(WHITE, 0.45f), 2);
        right_line(TextFormat("%.3f", start_.rate()), 56, Fade(WHITE, 0.9f), 10);
        right_line(TextFormat("%.0f km", start_.r() * rs_km),                   18, Fade(WHITE, 0.4f), 4);

        // 왼쪽: 도착 표시(위)와 안내(아래). 오른쪽과 같은 24칸 여백
        if (start_.at_horizon()) DrawTextEx(font, "horizon", Vector2{ 24, 22 }, 26, 1, Fade(WHITE, 0.7f));
        DrawTextEx(font, "space: start / pause    r: reset", Vector2{ 24, (float)H - 38 }, 16, 1, Fade(WHITE, 0.35f));
        EndDrawing();
    }
    UnloadShader(bh_shader);
    UnloadFont(font);
    UnloadMusicStream(sound);
    CloseAudioDevice();
    CloseWindow();
}